/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: the kids layer on top of Felucca. Everything here is behind CANOE_KIDS so the stock behaviour comes back
 * with CANOE_KIDS 0 and upstream Felucca changes still merge cleanly (the Gnomad way: new files, small hooks).
 *
 * main.c calls kids_boot after the last session is restored; the browser emulator (web/emu/felucca_web.c) too. HOME is
 * the band screen and HOME held the six tiles from then on (kids_ui; kids_draw.c draws them), so a host test that never
 * calls it still sees stock Felucca's HOME and menu.
 * Tests: tests/ui_test.c test_kids_*. web/emu/emu_test.mjs checks stock Felucca (it expects HOME at power-on):
 * run it on EMU_CFLAGS=-DCANOE_KIDS=0 sh web/emu/build.sh.
 */
/* CANOE_KIDS: core.h (1 by default). Included at the end of ui.c, so every build of the UI (the firmware, the
 * emulator, the host tests) has it; ui_input.c's SEQ calls kids_seq_tap */

static uint8_t kids_ui __attribute__((section(".pool")));     /* kids_boot ran: the band screen, the tiles */
static uint8_t kids_tile __attribute__((section(".pool")));   /* the tile picked (kids_draw.c KT_*), kept while it runs */
#define KIDS_TILES 4u                                  /* ui.menu: the six tiles (1..3 Felucca's menu, ABOUT, INFO) */

/* the track power-on shows as the drum grid: track 4 (Felucca's default DRUM part, engines.c TRK_DEF) when it is a
 * DRUM track, else the first DRUM track; NTRK when there is none (a restored session without drums) */
static uint32_t kids_drum_track(void)
{
    uint32_t i;
    if (drum_track(&trk[NTRK - 1u]))
        return NTRK - 1u;
    for (i = 0; i < NTRK; i++)
        if (drum_track(&trk[i]))
            return i;
    return NTRK;
}

/* Phase 2 (drum grid on the keys): power-on goes straight to the drum grid (SEQ > STEP on the DRUM track), so the
 * white keys are the 16 steps and the black keys the lanes from the first press. Called once the last session is
 * restored (project.c autosave_boot). No DRUM track: HOME, as stock */
/* the drum grid on the DRUM track: selected, SEQ > STEP shown. 0: no DRUM track (nothing changes) */
static int kids_drums_open(void)
{
    uint32_t d = kids_drum_track();
    if (d >= NTRK)
        return 0;
    track_select(d);                             /* (nothing when it is selected already) */
    ui.page = (uint8_t)page_first(FAM_SEQ);      /* STEP: on a DRUM track, the grid */
    ui.fam_last[FAM_SEQ] = ui.page;
    ui.home = 0;
    page_entered();
    return 1;
}

#if CANOE_KIDS && FELUCCA_SLICE
static void kids_snd_come(uint32_t k);
#endif
static __attribute__((unused)) void kids_boot(void)
{
#if CANOE_KIDS
    kids_ui = 1;
#if FELUCCA_SLICE
    slc_white = 1;                               /* the pieces of a sound on the white keys (kids_snd.c) */
    smp_come = kids_snd_come;
#endif
    (void)kids_drums_open();
#endif
}

/* SEQ tapped (ui_input.c, its page buttons): from any page outside SEQ (HOME, FX, SAVE ..), the drum grid, whichever
 * track was selected: one button back to the drums. On a SEQ page SEQ steps its pages as stock (STEP, DETAIL,
 * AUTOMATION), and ALGORITHM there picks another track (its piano roll). 1: done here */
static int kids_seq_tap(void)
{
#if CANOE_KIDS
    if (!ui.home && cur_page()->fam == FAM_SEQ)
        return 0;
    return kids_drums_open();
#else
    return 0;
#endif
}

/* ------------------------------------------------------ the band screen --- */
/* HOME shows the band (MIDI LEARN, a grown-up's tool, needs stock HOME's footer: stock while it is on) */
static int kids_band(void) { return kids_ui && ui.home && !ui.ml.on; }

/* the band from top to bottom: the drums first (kids_drum_track), then the other tracks in their order */
static uint32_t kids_nth(uint32_t n)
{
    uint32_t d = kids_drum_track();
    return d >= NTRK ? n : n == 0u ? d : n <= d ? n - 1u : n;
}
/* a track knob turned: the next track; on the band screen the row below (left: above) */
static void kids_track_turn(int32_t s)
{
    uint32_t n = song.sel;
    if (kids_band())
        for (n = 0; n < NTRK - 1u && kids_nth(n) != song.sel; n++)
            ;
    n = (uint32_t)clamp((int32_t)n + (s > 0 ? 1 : -1), 0, NTRK - 1);
    track_select(kids_band() ? kids_nth(n) : n);
}

/* KNOB 1..4 on the band screen, the same four for every sound: BRIGHT the engine's own tone control (below), WOBBLE the
 * LFO on the loudness (it never sounds out of tune), ECHO the delay send, LOUD the track's level */
static const param_desc_t *kids_param(uint32_t k, int16_t **vp)
{
    static const uint8_t BRIGHT[] = {
        P_E4, P_E4, P_E2, P_E7,          /* ANALOG CUT, DIGITAL IDX, PHASE DCW, LOFI TONE */
        P_E4, P_E4, P_E5, P_E3,          /* SAMPLE CUT, VOICE BUZZ, TRIO CUT, WHEEL TOP */
        P_E7, P_E2, P_E2, P_E2,          /* GRAIN TONE, PHYS BRIT, DRUM TONE, NOISE FREQ */
        P_E2, P_E7, P_E7,                /* FM6 MLVL, SLICE TONE, ADPCM FIR */
    };
    uint32_t e = TSEL->eng_req % NENGINES, id;
    k &= 3u;
    id = k == 1u ? P_LD_AMP : k == 2u ? P_DLY : k == 3u ? P_LEVEL : e < NELEM(BRIGHT) ? BRIGHT[e] : ENGINES[e]->knob[0];
    *vp = &TSEL->p[id];
    return track_desc(TSEL, id);
}

/* ------------------------------------------------------------ the tiles --- */
static uint8_t kids_menu(void) { return kids_ui ? KIDS_TILES : 1u; }   /* what HOME held opens (ui.menu) */

static void menu_close(void);
static void enc_drop(void);
static void confirm_open(uint32_t kind, uint32_t trk);
static void kids_go(uint32_t graph, uint32_t fam, uint32_t act)        /* a page, its action picked (OCT+ does it) */
{
    uint32_t i;
    for (i = 0; i < NPAGES - 1u && (PAGES[i].graph != graph || PAGES[i].fam != fam); i++)
        ;
    menu_close();
    ui.page = (uint8_t)i;
    ui.fam_last[fam] = ui.page;
    ui.home = 0;
    page_entered();
    ui.act = (uint8_t)act;
}
/* a project slot 0..3 that is used (or free): the current one if it is, else the first; 4 none */
static uint32_t kids_slot(int used)
{
    uint32_t i, cur = ((uint32_t)song.g[G_SLOT] - 1u) & 3u;
    if ((project_used(cur) != 0) == used)
        return cur;
    for (i = 0; i < 4u && (project_used(i) != 0) != used; i++)
        ;
    return i;
}
/* a tile opened: each goes to what Felucca already has for it */
static void kids_tile_open(void)
{
    uint32_t s;
    switch (kids_tile) {
    case 0:                                            /* SAVE: a free slot (all used: the current one, it asks first) */
        if ((s = kids_slot(0)) < 4u)
            song.g[G_SLOT] = (int16_t)(s + 1u);
        kids_go(GR_SLOTS, FAM_SAVE, 4);
        break;
    case 1:                                            /* MY SONGS: the saved ones, LOAD picked */
        if ((s = kids_slot(1)) >= 4u) {
            ui_message("NO SAVED SONGS YET");
            break;
        }
        song.g[G_SLOT] = (int16_t)(s + 1u);
        kids_go(GR_SLOTS, FAM_SAVE, 3);
        break;
    case 2:                                            /* START OVER: asked first (kids_over.c) */
        menu_close();
        confirm_open(CF_CLEAR_ALL, 0);
        break;
    case 3:
        kids_go(GR_NONE, FAM_TRK, 0);                  /* SPEED: CLOCK */
        ui_message("TURN KNOB 1");
        break;
    case 4:                                            /* NOTES: the scale of the track on the keys */
        if (drum_track(TSEL)) {
            ui_message("DRUMS HAVE NO NOTES");
            break;
        }
        kids_go(GR_SCALE, FAM_SCL, 0);
        ui_message("TURN KNOB 2");
        break;
    default:                                           /* LOUDNESS: the MIXER */
        kids_go(GR_TRK, FAM_TRK, 0);
        ui_message("TURN KNOB 1");
        break;
    }
}
/* any knob moves (SELECT is the one the screen names), OCT+ opens, OCT- goes back */
static void kids_tiles_input(uint32_t up, uint32_t dn)
{
    int32_t s = 0;
    uint32_t k;
    for (k = 0; k < NE; k++)
        s += panel_enc(k);
    if (s)
        kids_tile = (uint8_t)clamp((int32_t)kids_tile + s, 0, 5);
    if (up)
        kids_tile_open();
    else if (dn)
        menu_close();
    enc_drop();
}

#if CANOE_KIDS
static uint32_t keys_mode(void);
/* a pass whose buttons a kids screen took (ui_input returns): one down now is no tap or hold later, no layer is open */
static int kids_taken(uint32_t now)
{
#define KD(b) ((fm1_in.buttons >> panel.btn[b]) & 1u)
    ui.home_t0 = KD(B_HOME) ? now | 3u : 0u;
    ui.rec_t0 = KD(B_REC) ? now | 3u : 0u;
    ui.save_t0 = KD(B_SAVE) ? now | 3u : 0u;
#undef KD
    ui.pg_down = 0;
    kb_mask = perf_mask = 0;
    kb_lock = 0;
    song.grid = (uint8_t)keys_mode();
    return 1;
}
#include "kids_loop.c"           /* REC: a loop with a 4-3-2-1 count-in */
#if FELUCCA_SLICE
#include "kids_snd.c"            /* EDIT: MY SOUNDS, the sample player */
#else
static int kids_snd_on(void) { return 0; }
static void kids_snd_close(int keep) { (void)keep; }
#endif
#include "kids_over.c"           /* HOME + SAVE held: start over, and the old song back */
#endif
