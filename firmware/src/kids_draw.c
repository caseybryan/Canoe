/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: what the kids layer draws (kids.c has the behaviour under it). Included by ui_draw.c, before ui_draw_page.
 *   THE BAND    HOME once kids_boot has run: the four tracks as rows, the one the keys play tall with its picture and
 *               its sound's name, and KNOB 1..4 along the bottom as BRIGHT WOBBLE ECHO LOUD.
 *   THE TILES   HOME held (ui.menu KIDS_TILES): six pictures, SAVE, MY SONGS, START OVER, SPEED, NOTES, LOUDNESS. A knob
 *               moves, OCT+ opens, OCT- or HOME goes back; HOME held again is Felucca's own menu, for grown-ups.
 * The design: project files, designs/main-screen/main-screen-AC.png. Neutrals come from the palette, the colours are
 * fixed (a track is known by its colour), in the GREY palette too (kd_begin). */
#if CANOE_KIDS
#include "kids_art.h"                                  /* tools/gen_kids_art.py */

#define KRGB(r, g, b) (uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3)
#define K_GREEN KRGB(80, 220, 120)
#define K_RED KRGB(240, 80, 75)
#define K_GOLD KRGB(250, 200, 40)
#define K_BLUE KRGB(75, 150, 255)
#define K_ORANGE KRGB(255, 140, 40)
#define K_PURPLE KRGB(175, 115, 255)
#define K_TEAL KRGB(40, 200, 180)
#define K_PINK KRGB(255, 95, 155)
enum { KR_DRUMS, KR_BASS, KR_CHORDS, KR_TUNE };
static const char *const KR_NAME[4] = {"DRUMS", "BASS", "CHORDS", "TUNE"};
static const uint16_t KR_COL[4] = {K_ORANGE, K_PURPLE, K_TEAL, K_PINK};
static const uint16_t KK_COL[4] = {K_RED, K_GOLD, K_GREEN, K_BLUE};

/* the rows: 27 .. 203, the picked one 74 tall, the others 31, 3 between them; the knobs under them */
#define KB_TOP 27
#define KB_TALL 74
#define KB_LOW 31
#define KB_GAP 3
#define KB_RW 232
#define KB_KNOBS 206
#define KB_KH 30

static struct {
    uint32_t head, row[NTRK], knob[4], tiles;
    uint8_t shown;                                     /* the band was the last frame's page */
} kd __attribute__((section(".pool")));

/* the GREY palette draws every ramp gray (gfx.c): off while a kids canvas is drawn, so its colours stay */
static uint8_t kd_mono;
static void kd_begin(uint32_t w, uint32_t h)
{
    kd_mono = ux.mono;
    if (kd_mono) {
        ux.mono = 0;
        ux.gen++;
    }
    cv_begin(w, h, T_BG);
}
static void kd_end(uint32_t x, uint32_t y)
{
    cv_blit(x, y);
    if (kd_mono) {
        ux.mono = 1;
        ux.gen++;
    }
}
static void kd_art(int32_t x, int32_t y, uint32_t px, const uint8_t *d, uint16_t fg, uint16_t bg)
{
    cv_alpha(x, y, px, px, d, ramp(fg, bg));
}

/* what track c is called: DRUMS when it plays drums, else its place in the band (engines.c TRK_DEF: 1 the bass, 2 the
 * chords, 3 the tune; a track 4 that plays no drums is another tune). Its sound may be any: the name stays */
static uint32_t kd_role(uint32_t c)
{
    return drum_track(&trk[c]) ? KR_DRUMS : c == 0u ? KR_BASS : c == 1u ? KR_CHORDS : KR_TUNE;
}

/* the header: play / stop, SPEED and its number, the four beats of the bar, REC, the battery. A message takes the place
 * of the speed and the beats */
static void kd_head(void)
{
    int32_t beat = click_beat_now(), x, i;
    uint32_t rec = (song.rec >> song.sel) & 1u ? 2u : song.rec != 0u;
    uint32_t sig = (uint32_t)song.playing + (uint32_t)(beat + 1) * 2u + rec * 16u + (uint32_t)batt_shown() * 64u +
                   (ui.bpm_t != 0) * 512u + (uint32_t)song.g[G_BPM] * 1024u + (ui.msg_t ? str_hash(7u, ui.msg) : 0u);
    char b[8];
    if (!ui.force && sig == kd.head)
        return;
    kd.head = sig;
    kd_begin(240, H_HEAD);
    cv_icon_mid(6, H_HEAD / 2, 16, song.playing ? ICON_X_PLAY : ICON_X_STOP, song.playing ? K_GREEN : T_MID, T_BG);
    if (ui.msg_t) {
        const char *m = ui.msg;
        x = 26;
        if (m[0] == MSG_NOFILE[0]) {
            x += cv_icon_mid(x, H_HEAD / 2, 16, ICON_X_NOFILE, K_GOLD, T_BG) + 4;
            m++;
        }
        if (!head_is_hint(m) && text_w(&AF_M, m) <= HEAD_BAT_X - 4 - x)
            cv_text(x, HEAD_MY, &AF_M, m, T_TEXT);
        else
            cv_free_hint(x, HEAD_SY, m, T_TEXT, T_BG, HEAD_BAT_X - 4 - x);
    } else {
        fmt_int(b, song.g[G_BPM]);
        x = cv_text(26, HEAD_MY, &AF_M, "SPEED ", T_TEXT);
        cv_text(x, HEAD_MY, &AF_M, b, ui.bpm_t ? K_GREEN : T_TEXT);
        for (i = 0; i < 4; i++)
            cv_rrect(130 + i * 13, 8, 8, 8, 4, i == beat ? K_GREEN : T_RAISE, T_BG);
        if (rec)
            cv_icon_mid(190, H_HEAD / 2, 16, rec == 2u ? ICON_X_REC : ICON_X_REC_O, T_REC, T_BG);
    }
    draw_battery(HEAD_BAT_X);
    kd_end(0, Y_HEAD);
}

/* the 16 steps of the page of track c's pattern that plays (stopped: its first): a block a note, a dash none, a frame
 * round the one playing. x0: the first, d: from one to the next; base: the row the blocks stand on */
static void kd_steps(const track_t *t, int32_t x0, int32_t d, int32_t base, uint32_t p0, uint32_t len, uint32_t ph,
                     uint16_t c, uint16_t bg)
{
    const step_t *s = seq_steps(t);
    uint32_t i;
    for (i = 0; i < 16u && p0 + i < len; i++) {
        int32_t x = x0 + (int32_t)i * d;
        int on = step_on(&s[p0 + i]);
        if (i == ph) {
            cv_rrect(x - 2, base - 9, 12, 11, 3, T_TEXT, bg);
            cv_rrect(x - 1, base - 8, 10, 9, 2, bg, T_TEXT);
        }
        if (on)
            cv_rrect(x, base - 7, 8, 7, 2, c, bg);
        else
            cv_rect(x, base - 4, 8, 2, T_RAISE);
    }
}

static void kd_row(uint32_t c, int32_t y)
{
    const track_t *t = &trk[c];
    uint32_t sel = c == song.sel, mute = t->p[P_MUTE] != 0, role = kd_role(c), lit = (uint32_t)midi_lit(c);
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pg = song.playing ? t->seq_idx / 16u : 0u, ph, sig;
    int32_t h = sel ? KB_TALL : KB_LOW, x, w;
    uint16_t col = mute ? T_MID : KR_COL[role], bg;
    char b[16];
    if (pg * 16u >= len)
        pg = 0;
    ph = song.playing ? t->seq_idx % 16u : 0xFFu;
    trk_short_name(c, b);
    sig = str_hash(1u + sel + mute * 2u + lit * 4u + role * 8u + (uint32_t)y * 32u, b) + steps_hash(t) * 31u + pg * 7919u +
          ph * 104729u + len * 1299709u;
    if (!ui.force && sig == kd.row[c])
        return;
    kd.row[c] = sig;
    kd_begin(KB_RW, (uint32_t)h);
    bg = sel ? ux_mix(T_BG, col, 22) : T_SURF;
    if (sel) {
        cv_rrect(0, 0, KB_RW, h, 8, col, T_BG);
        cv_rrect(2, 2, KB_RW - 4, h - 4, 6, bg, col);
    } else {
        cv_rrect(0, 0, KB_RW, h, 8, T_SURF, T_BG);
    }
    if (mute) {                                        /* its loudness is off: QUIET, and no colour */
        w = text_w(&AF_S, "QUIET") + 12;
        x = KB_RW - 7 - w;
        cv_rrect(x, 5, w, 14, 7, T_RAISE, bg);
        cv_text_in(x, 5 + CAP_IN(S, 14), w, &AF_S, "QUIET", T_TEXT, T_RAISE);
    } else if (sel) {
        cv_text_r(KB_RW - 9, 6, &AF_S, "ON KEYS", col, bg);
    }
    if (sel) {
        int big = 1;
        const char *p;
        kd_art(8, 10, KA_DISC_PX, KA_DISC[0], lit ? T_TEXT : col, bg);
        kd_art(8 + (KA_DISC_PX - KA_TRK_L_PX) / 2, 10 + (KA_DISC_PX - KA_TRK_L_PX) / 2, KA_TRK_L_PX, KA_TRK_L[role], T_BG,
               lit ? T_TEXT : col);
        cv_text_on(58, 6, &AF_S, KR_NAME[role], col, bg);
        for (p = b; *p; p++)                           /* (L has no Z and few signs: such a name in M) */
            big &= *p == ' ' || glyph_at(&AF_L, (uint8_t)*p) >= 0;
        if (big && text_w(&AF_L, b) <= KB_RW - 58 - 8)
            cv_text_on(57, 20, &AF_L, b, T_TEXT, bg);
        else
            cv_free_text(58, 28, &AF_M, b, T_TEXT, bg, KB_RW - 58 - 8);
        kd_steps(t, 59, 10, h - 8, pg * 16u, len, ph, col, bg);
    } else {
        kd_art(8, (h - KA_TRK_S_PX) / 2, KA_TRK_S_PX, KA_TRK_S[role], lit ? T_TEXT : col, bg);
        x = cv_text_on(34, 3, &AF_S, KR_NAME[role], mute ? T_MID : T_TEXT, bg) + 7;
        cv_free_text(x, 3, &AF_S, b, T_MID, bg, KB_RW - 62 - x);
        kd_steps(t, 35, 12, h - 4, pg * 16u, len, ph, col, bg);
    }
    kd_end(4, (uint32_t)y);
}

static void kd_knobs(void)
{
    static const char *const W[4] = {"BRIGHT", "WOBBLE", "ECHO", "LOUD"};
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        int16_t *vp;
        const param_desc_t *d = kids_param(k, &vp);
        int32_t fill = clamp((int32_t)(*vp - d->min) * (CARD_W - 8) / (d->max > d->min ? d->max - d->min : 1), 0, CARD_W - 8);
        uint32_t hot = ui.hot_t && ui.hot_col == k, sig = 1u + hot + (uint32_t)fill * 2u;
        if (!ui.force && sig == kd.knob[k])
            continue;
        kd.knob[k] = sig;
        kd_begin(CARD_W, KB_KH);
        cv_rrect(0, 0, CARD_W, KB_KH, 6, T_SURF, T_BG);
        cv_text_in(0, 4, CARD_W, &AF_S, W[k], hot ? KK_COL[k] : T_TEXT, T_SURF);
        cv_rrect(4, KB_KH - 9, CARD_W - 8, 5, 2, T_RAISE, T_SURF);
        if (fill)
            cv_rrect(4, KB_KH - 9, fill < 5 ? 5 : fill, 5, 2, KK_COL[k], T_RAISE);
        kd_end((uint32_t)CARD_X(k), KB_KNOBS);
    }
}

static void kids_band_draw(void)
{
    uint32_t n;
    int32_t y = KB_TOP;
    if (ui.force) {                                    /* the BG round the strips, they cover the rest */
        lcd_fill(0, H_HEAD, 240, KB_TOP - H_HEAD, T_BG);
        lcd_fill(0, KB_TOP, 4, KB_KNOBS - KB_TOP, T_BG);
        lcd_fill(4 + KB_RW, KB_TOP, 240 - 4 - KB_RW, KB_KNOBS - KB_TOP, T_BG);
    }
    kd_head();
    for (n = 0; n < NTRK; n++) {
        uint32_t c = kids_nth(n);
        int32_t h = c == song.sel ? KB_TALL : KB_LOW;
        kd_row(c, y);
        y += h;
        if (ui.force)
            lcd_fill(4, (uint32_t)y, KB_RW, KB_GAP, T_BG);
        y += KB_GAP;
    }
    if (ui.force) {
        uint32_t k;
        lcd_fill(0, KB_KNOBS, 3, KB_KH, T_BG);
        for (k = 0; k < 4u; k++) {
            uint32_t x = (uint32_t)(CARD_X(k) + CARD_W);
            lcd_fill(x, KB_KNOBS, k < 3u ? 2u : 240u - x, KB_KH, T_BG);
        }
        lcd_fill(0, KB_KNOBS + KB_KH, 240, 240 - KB_KNOBS - KB_KH, T_BG);
    }
    kd_knobs();
}
/* the page changed between the band and the others without ui.force (MIDI LEARN on or off over it) */
static int kids_band_shown(void)
{
    uint8_t now = (uint8_t)kids_band();
    if (now != kd.shown)
        ui.force = 1;
    kd.shown = now;
    return now;
}

/* ------------------------------------------------------------ the tiles --- */
enum { KT_SAVE, KT_SONGS, KT_OVER, KT_SPEED, KT_NOTES, KT_LOUD, KT_N };
#define KT_W 74
#define KT_H 84
#define KT_X(i) (5 + (int32_t)((i) % 3u) * 78)
#define KT_Y(i) (28 + (int32_t)((i) / 3u) * 88)
static void kids_tiles_draw(void)
{
    static const char *const W[KT_N] = {"SAVE", "MY SONGS", "START OVER", "SPEED", "NOTES", "LOUDNESS"};
    static const uint16_t C[KT_N] = {K_BLUE, K_TEAL, K_RED, K_GREEN, K_PURPLE, K_GOLD};
    static const khint_t KEYS[3] = {{KC_SELECT, "PICK"}, {KC_OCTUP, "OPEN"}, {KC_HOME, "BACK"}};
    uint32_t i, sig = 1u + kids_tile + (ui.msg_t ? str_hash(7u, ui.msg) : 0u);
    if (ui.msg_t && !--ui.msg_t)
        sig = 1u + kids_tile;
    if (!ui.force && sig == kd.tiles)
        return;
    kd.tiles = sig;
    if (ui.force) {
        lcd_fill(0, H_HEAD, 240, 4, T_BG);
        for (i = 0; i < 2u; i++) {                     /* beside and under each row of tiles */
            uint32_t y = (uint32_t)KT_Y(i * 3u), k;
            lcd_fill(0, y, (uint32_t)KT_X(0), KT_H, T_BG);
            for (k = 0; k < 3u; k++) {
                uint32_t x = (uint32_t)KT_X(k) + KT_W;
                lcd_fill(x, y, (k < 2u ? (uint32_t)KT_X(k + 1u) : 240u) - x, KT_H, T_BG);
            }
            lcd_fill(0, y + KT_H, 240, i ? 240u - y - KT_H : 4u, T_BG);
        }
    }
    kd_begin(240, H_HEAD);
    cv_text(8, HEAD_MY, &AF_M, ui.msg_t ? ui.msg : "SETTINGS", ui.msg_t ? K_GOLD : T_TEXT);
    kd_end(0, Y_HEAD);
    for (i = 0; i < KT_N; i++) {
        int on = i == kids_tile;
        uint16_t bg = on ? C[i] : T_SURF;
        kd_begin(KT_W, KT_H);
        cv_rrect(0, 0, KT_W, KT_H, 8, bg, T_BG);
        kd_art((KT_W - KA_TILE_PX) / 2, 15, KA_TILE_PX, KA_TILE[i], on ? T_BG : C[i], bg);
        cv_text_in(0, 61, KT_W, &AF_S, W[i], on ? T_BG : T_TEXT, bg);
        kd_end((uint32_t)KT_X(i), (uint32_t)KT_Y(i));
    }
    kd_begin(240, 24);
    cv_key_row(8, 232, 4, KEYS, 3, 7u, T_BG);
    kd_end(0, 212);
}
#endif
