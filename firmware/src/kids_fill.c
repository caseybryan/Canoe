/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: BEAT FILL, something wild over the beat while a key is held; let go, and the band is back where it would have
 * been. Included by kids.c after kids_set.c, whose screen this is (KW_FILL, drawn by kids_set_draw.c); the drums' half is
 * kids_seq.c's kf, the other half Felucca's effects on the whole band (perform.c, perf_kids).
 *   ARP held   on the band screen, the drum grid, STOP AND GO, VERSE AND CHORUS, SURPRISE ME: a drum roll that gets
 *              faster. The keys stay what they are there
 *   ARP tapped   the screen: four cards, four white keys each (a black key is the white one on its left)
 *              ROLL     SLOW QUICK FAST CRAZY     SMASH   a fill on all the drums: TOMS ROCK CLAPS WILD
 *              STUTTER  the band's last bit again and again, SLOW QUICK FAST, or backwards
 *              ALONE    one part, the others silent: DRUMS BASS CHORDS TUNE
 *              Keys of different cards go together (ROLL before SMASH). OCT-, OCT+, HOME back; EDIT Felucca's ARP page
 * All start on the next 1/16 (ALONE at once). A quick tap lasts half a beat, so it is always heard. Stopped, a press
 * starts the band; over an empty song it stops again after. Nothing here changes the song. */
#define KF_ARP_MS 180u                                 /* ARP held this long is a roll, not a tap */
static struct {
    uint32_t dn;                                       /* the keys pressed on the screen and still held */
    uint32_t t0[4], arp_t;                             /* fm1_ms: when each card's fill began, ARP's press */
    uint8_t key[4];                                    /* the fill of each card, 1..4 its key (ROLL: 5 ARP's), 0 none */
    uint8_t arp;                                       /* ARP: 1 down, 2 it rolls */
    uint8_t own;                                       /* the transport runs for a fill over an empty song */
} kfu __attribute__((section(".pool")));

static int kids_fill_lit(uint32_t k)
{
    uint32_t w = kids_white_key(k), c = kfu.key[(w / 4u) & 3u];
    return c == KF_BUILD || c == (w & 3u) + 1u;
}
/* the FM-1 is on a page where ARP is a fill's */
static int kids_fill_here(void)
{
    if (!kids_ui || ui.menu || ui.confirm || ui.uboot || name_on() || ui.layer || ui.ly || ui.ml.on || klu.open || kids_snd_on())
        return 0;
    return kw.open ? kids_parts_on() && !kw.ask : kids_band() || grid_on();
}
/* a fill just pressed: is there something to hear, and is the band playing? */
static void kids_fill_begin(uint32_t card, uint32_t drum)
{
    if (card < 2u && drum >= NTRK)
        ui_message("NO DRUMS IN THIS SONG");
    else if (card < 2u && trk[drum].p[P_MUTE])
        ui_message("THE DRUMS ARE QUIET");
    else if (kfu.key[card] == KF_BUILD)
        ui_message("DRUM ROLL");
    if (!song.playing && !transport_busy()) {
        kfu.own = (uint8_t)kids_song_empty();
        transport_req = 1;
    }
}
/* each pass, before anything else reads the buttons, on every page (ui_input.c): what is held -> kf, perf_kids */
static void kids_fill_poll(uint32_t pressed, uint32_t notes)
{
    uint32_t i, k, drum = kids_drum_track(), fx = 0, w, half = beat_samples() / (2u * FS / 1000u);
    uint32_t btn = 1u << panel.btn[B_ARP], key[4] = {0, 0, 0, 0};
    int here = kids_fill_here(), open = here && kw.open == KW_FILL;
    if (!here)
        kfu.arp = 0;
    else if (pressed & btn) {
        kfu.arp = open ? 2 : 1;
        kfu.arp_t = fm1_ms;
    }
    if (kfu.arp && !(fm1_in.buttons & btn)) {
        if (kfu.arp == 1u) {                           /* let go soon: the screen */
            kids_set_open(KW_FILL);
            song.grid = (uint8_t)keys_mode();          /* (the keys are silent from now on) */
            ui_message("HOLD A KEY");
        }
        kfu.arp = 0;
    } else if (kfu.arp == 1u && fm1_ms - kfu.arp_t >= KF_ARP_MS)
        kfu.arp = 2;
    kfu.dn = open ? (kfu.dn & fm1_in.notes) | notes : 0u;
    for (k = 0; k < 27u; k++)                          /* (more of one card: the one on the right) */
        if ((kfu.dn >> k) & 1u) {
            w = kids_white_key(k);
            key[(w / 4u) & 3u] = (w & 3u) + 1u;
        }
    if (kfu.arp == 2u)
        key[0] = KF_BUILD;
    for (i = 0; i < 4u; i++) {
        if (key[i] && key[i] != kfu.key[i]) {
            kfu.key[i] = (uint8_t)key[i];
            kfu.t0[i] = fm1_ms;
            kids_fill_begin(i, drum);
        } else if (!key[i] && fm1_ms - kfu.t0[i] >= half)
            kfu.key[i] = 0;
    }
    w = drum >= NTRK ? 0u : kfu.key[0] ? kfu.key[0] : kfu.key[1] ? KF_SMASH + kfu.key[1] : 0u;
    if (!kf.want)
        kf.trk = (uint8_t)(drum & 3u);
    kf.want = (uint8_t)(kf.trk == drum ? w : 0u);
    if (kfu.key[2]) {
        i = kfu.key[2] - 1u;                           /* PF_R8 PF_R16 PF_R32 PF_REV */
        if (!((perf_avail() >> i) & 1u))               /* (a slow song: too long to keep) */
            i = PF_R16;
        fx = PF_BIT(i);
        if (!(perf_kids & fx))
            perf_ord[i] = ++perf_seq;
    }
    if (kfu.key[3])
        fx |= PF_MUTE & ~(PF_BIT(PF_M1) << kids_nth(kfu.key[3] - 1u));
    perf_kids = fx;
    if (kfu.own && !w && !fx && song.playing) {
        if (kids_song_empty())
            transport_req = 2;
        kfu.own = 0;
    }
}
