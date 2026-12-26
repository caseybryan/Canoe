/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: start over. Included by kids.c; kids_keep.c clears the song and keeps the old one, kids_draw.c draws this.
 *   HOME + SAVE held together, on any page: KEEP HOLDING, a bar fills; let go before it is full and nothing happened.
 *              The two are neighbours on the panel and act on release only, so neither does its own job first, and
 *              neither is a button of the loop screen (REC, OCT-, OCT+).
 *   START OVER?   (the START OVER tile and Felucca's CLEAR ALL come here too: ui.confirm CF_CLEAR_ALL)
 *              OCT+ yes      OCT- no      PLAY  the old song back, once there is one
 *   ALL NEW    OCT-  the old song back      OCT+, or anything else: go on
 * Later the old song is still there: START OVER again and PLAY, or SAVE held while nothing has changed. */
enum { KO_OFF, KO_HOLD, KO_NEW };
static struct {
    uint8_t st;                                        /* KO_* */
    uint8_t spent;                                     /* this hold is over: one of the two must be let go of first */
    uint32_t t0;                                       /* fm1_ms both were down */
} ko __attribute__((section(".pool")));
#define KO_HOLD_MS 1500u

static int kids_set_on(void);                          /* kids_set.c */
static void kids_set_close(void);
static int kids_song_empty(void);
static int kids_song_kept(void);                       /* kids_keep.c */
static int kids_song_new(void);
static int kids_song_back(void);
static int kids_song_same(void);

static int kids_over_on(void) { return ko.st != KO_OFF; }
static void kids_over_set(uint32_t st)
{
    ko.st = (uint8_t)st;
    ui.force = 1;
}
static void kids_over_yes(void)                        /* ui_input.c: OCT+ in the dialog */
{
    if (!kids_song_new()) {
        ui_message("CAN'T START OVER");
        return;
    }
    klu.bars = 0;                                      /* (loops MEDIUM again) */
    ui.msg_t = 0;
    ui.msg2[0] = 0;
    if (!kids_drums_open())                            /* as at power-on */
        go_home();
    kids_over_set(KO_NEW);
}
static void kids_over_back(void)
{
    int ok = kids_song_back();
    kids_over_set(KO_OFF);
    if (ok)
        go_home();
    ui.msg2[0] = 0;
    ui_message(ok ? "OLD SONG IS BACK" : "NO OLD SONG");
}
static int kids_new_undo(void);                        /* kids_new.c */
/* SAVE held (Felucca's undo): just after a start over it is that, after a surprise the kid's own loops. 1: done here */
static int kids_over_undo(void)
{
    if (!kids_ui || undo.trk)
        return 0;
    if (!kids_song_same())
        return kids_new_undo();
    kids_over_back();
    return 1;
}

/* each pass, before the loop screen's buttons and Felucca's (ui_input.c). 1: taken, nothing else reads them */
static int kids_over_input(uint32_t pressed, uint32_t notes, uint32_t now)
{
#define KP(b) ((pressed >> panel.btn[b]) & 1u)
    uint32_t both = 1u << panel.btn[B_HOME] | 1u << panel.btn[B_SAVE], k;
    int32_t s = 0;
    if (!kids_ui)
        return 0;
    if ((fm1_in.buttons & both) != both) {
        ko.spent = 0;
        if (ko.st == KO_HOLD) {                        /* let go too soon: nothing happened */
            kids_over_set(KO_OFF);
            return kids_taken(now);
        }
    } else if (ko.st != KO_HOLD && !ko.spent && !ui.confirm && !ui.uboot && !name_on() && !ui.layer && !ui.ly && !ui.ml.on) {
        if (klu.open) {                                /* a loop being made: as HOME alone leaves it */
            if (kl.st == KL_WAIT || kl.st == KL_COUNT)
                kids_loop_cancel();
            else if (kl.st == KL_REC)
                (void)kids_loop_finish();
            kids_loop_close();
        }
        if (kids_snd_on())
            kids_snd_close(0);
        if (kids_set_on())
            kids_set_close();
        if (ui.menu)
            menu_close();
        ko.t0 = fm1_ms;
        kids_over_set(KO_HOLD);
    }
    if (ko.st == KO_HOLD) {
        if (ui.confirm || ui.menu || name_on())        /* (the editor opened something) */
            kids_over_set(KO_OFF);
        else if (fm1_ms - ko.t0 >= KO_HOLD_MS) {
            kids_over_set(KO_OFF);
            confirm_open(CF_CLEAR_ALL, 0);
        }
        ko.spent = 1;
        enc_drop();
        return kids_taken(now);
    }
    if (ui.confirm == CF_CLEAR_ALL && KP(B_PLAY) && kids_song_kept()) {
        ui.confirm = 0;
        kids_over_back();
        return kids_taken(now);
    }
    if (ko.st != KO_NEW)
        return 0;
    if (KP(B_OCTDN)) {
        kids_over_back();
        return kids_taken(now);
    }
    if (KP(B_OCTUP)) {
        kids_over_set(KO_OFF);
        return kids_taken(now);
    }
    for (k = 0; k < NE; k++)
        s |= panel_enc(k);
    if (pressed || notes || s || ui.menu || ui.confirm || name_on())
        kids_over_set(KO_OFF);                         /* (a button or a key does what it always does) */
    return 0;
#undef KP
}
