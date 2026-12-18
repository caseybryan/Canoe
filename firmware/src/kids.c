/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: the kids layer on top of Felucca. Everything here is behind CANOE_KIDS so the stock behaviour comes back
 * with CANOE_KIDS 0 and upstream Felucca changes still merge cleanly (the Gnomad way: new files, small hooks).
 *
 * main.c calls kids_boot after the last session is restored; the browser emulator (web/emu/felucca_web.c) too.
 * Tests: tests/ui_test.c test_kids_boot. web/emu/emu_test.mjs checks stock Felucca (it expects HOME at power-on):
 * run it on EMU_CFLAGS=-DCANOE_KIDS=0 sh web/emu/build.sh.
 */
/* CANOE_KIDS: core.h (1 by default). Included at the end of ui.c, so every build of the UI (the firmware, the
 * emulator, the host tests) has it; ui_input.c's SEQ calls kids_seq_tap */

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

static __attribute__((unused)) void kids_boot(void)
{
#if CANOE_KIDS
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
