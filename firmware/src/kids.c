/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: the kids layer on top of Felucca. Everything here is behind CANOE_KIDS so the stock behaviour comes back
 * with CANOE_KIDS 0 and upstream Felucca changes still merge cleanly (the Gnomad way: new files, small hooks).
 *
 * Included after project.c (it uses ui.c, seq.c and project.c), before main.c, which calls kids_boot. The browser
 * emulator (web/emu/felucca_web.c) includes and calls it the same way.
 * Tests: tests/ui_test.c test_kids_boot. web/emu/emu_test.mjs checks stock Felucca (it expects HOME at power-on):
 * run it on EMU_CFLAGS=-DCANOE_KIDS=0 sh web/emu/build.sh.
 */
#ifndef CANOE_KIDS
#define CANOE_KIDS 1             /* 1: the kids layer; 0: stock Felucca */
#endif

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
 * restored (project.c autosave_boot). No DRUM track: HOME, as stock. Afterwards SEQ comes back to the grid
 * (open_family remembers STEP) while the DRUM track is selected */
static void kids_boot(void)
{
#if CANOE_KIDS
    uint32_t d = kids_drum_track();
    if (d >= NTRK)
        return;
    track_select(d);                             /* (nothing when it is selected already) */
    ui.page = (uint8_t)page_first(FAM_SEQ);      /* STEP: on a DRUM track, the grid */
    ui.fam_last[FAM_SEQ] = ui.page;
    ui.home = 0;
    page_entered();
#endif
}
