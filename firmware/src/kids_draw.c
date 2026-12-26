/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: what the kids layer draws (kids.c has the behaviour under it). Included by ui_draw.c, before ui_draw_page.
 *   THE BAND    HOME once kids_boot has run: the four tracks as rows, the one the keys play tall with its picture and
 *               its sound's name, and KNOB 1..4 along the bottom as BRIGHT WOBBLE ECHO LOUD.
 *   THE TILES   HOME held (ui.menu KIDS_TILES): six pictures, SAVE, MY SONGS, START OVER, SPEED, NOTES, LOUDNESS. A knob
 *               moves, OCT+ opens, OCT- or HOME goes back; HOME held again is Felucca's own menu, for grown-ups.
 * The design: project files, designs/main-screen/main-screen-AC.png. Neutrals come from the palette, the colours are
 * fixed (a track is known by its colour), in the GREY palette too (kd_begin). */
#if CANOE_KIDS
static const char *const KY_NAME[SV_N];                /* kids_set_draw.c: the silly voices */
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
enum { KT_SAVE, KT_SONGS, KT_OVER, KT_SPEED, KT_NOTES, KT_LOUD, KT_N };   /* the tiles */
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
    uint32_t head, row[NTRK], knob[4], tiles, loop[4], over, snd[4], set[10];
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
/* the round a track's picture sits on (-: round in every style) */
#define KA_DISC_PX 42
static void kd_disc(int32_t x, int32_t y, uint16_t fg, uint16_t bg)
{
    cv_rrect(x, y, KA_DISC_PX, KA_DISC_PX, -KA_DISC_PX / 2, fg, bg);
}

/* what track c is called: DRUMS when it plays drums, else its place in the band (engines.c TRK_DEF: 1 the bass, 2 the
 * chords, 3 the tune; a track 4 that plays no drums is another tune). Its sound may be any: the name stays */
static uint32_t kd_role(uint32_t c)
{
    return drum_track(&trk[c]) ? KR_DRUMS : c == 0u ? KR_BASS : c == 1u ? KR_CHORDS : KR_TUNE;
}
static const char *kd_name(uint32_t c) { return KR_NAME[kd_role(c)]; }

/* the header: play / stop, SPEED and its number (a song with a chorus: which part plays; the speed as it turns), the four beats of the bar, REC, the battery. A message takes the place
 * of the speed and the beats */
static const uint16_t KV_COL[2] = {K_BLUE, K_GOLD};    /* the verse, the chorus */
static void kd_head(void)
{
    int32_t beat = click_beat_now(), x, i;
    uint32_t rec = (song.rec >> song.sel) & 1u ? 2u : song.rec != 0u;
    uint32_t sig = (uint32_t)song.playing + (uint32_t)(beat + 1) * 2u + rec * 16u + (uint32_t)batt_shown() * 64u +
                   (ui.bpm_t != 0) * 512u + (uint32_t)song.g[G_BPM] * 1024u + (ui.msg_t ? str_hash(7u, ui.msg) : 0u) +
                   (kv.on ? 1u + kv.cur : 0u) * 0x1000000u;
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
        if (kv.on && !ui.bpm_t)
            cv_text(26, HEAD_MY, &AF_M, KV_NAME[kv.cur], KV_COL[kv.cur]);
        else {
            fmt_int(b, song.g[G_BPM]);
            x = cv_text(26, HEAD_MY, &AF_M, "SPEED ", T_TEXT);
            cv_text(x, HEAD_MY, &AF_M, b, ui.bpm_t ? K_GREEN : T_TEXT);
        }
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
    uint32_t sel = c == song.sel, quiet = t->p[P_MUTE] != 0, stop = (kp.want >> c) & 1u;
    uint32_t mute = quiet | stop, role = kd_role(c), lit = (uint32_t)midi_lit(c), voice = silly_of(t);
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pg = song.playing ? t->seq_idx / 16u : 0u, ph, sig;
    int32_t h = sel ? KB_TALL : KB_LOW, x, w;
    uint16_t col = mute ? T_MID : KR_COL[role], bg;
    char b[16];
    if (pg * 16u >= len)
        pg = 0;
    ph = song.playing ? t->seq_idx % 16u : 0xFFu;
    trk_short_name(c, b);
#if FELUCCA_SLICE
    if (kids_snd_name(t))                              /* (kids_snd.c: SOUND 1 .. 3, BEAT) */
        str_cpy(b, kids_snd_name(t), sizeof b);
#endif
    sig = str_hash(1u + sel + mute * 2u + lit * 4u + role * 8u + (uint32_t)y * 32u, b) + steps_hash(t) * 31u + pg * 7919u +
          ph * 104729u + len * 1299709u + stop * 15485863u + voice * 32452843u;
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
    if (mute) {                                        /* its part is stopped, or its loudness off: no colour */
        const char *why = stop ? "STOPPED" : "QUIET";
        w = text_w(&AF_S, why) + 12;
        x = KB_RW - 7 - w;
        cv_rrect(x, 5, w, 14, 7, T_RAISE, bg);
        cv_text_in(x, 5 + CAP_IN(S, 14), w, &AF_S, why, T_TEXT, T_RAISE);
    } else if (sel || voice) {                         /* (a silly voice: which) */
        cv_text_r(KB_RW - 9, sel ? 6 : 3, &AF_S, voice ? KY_NAME[voice] : "ON KEYS", col, bg);
    }
    if (sel) {
        int big = 1;
        const char *p;
        kd_disc(8, 10, lit ? T_TEXT : col, bg);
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
        cv_free_text(x, 3, &AF_S, b, T_MID, bg, KB_RW - (stop ? 78 : 62) - x);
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

/* -------------------------------------------------------- the loop screen --- */
/* REC (kids_loop.c): the track and what to do now, the four beats counted down (recording: a red bar; after it: what
 * the buttons do), the loop's steps a row a bar, and KNOB 1's length */
#define KL_CARD_Y 28
#define KL_CARD_H 52
#define KL_MID_Y 84
#define KL_MID_H 66
#define KL_ROWS_Y 153
#define KL_ROW 13
#define KL_FOOT_Y 209
#define KL_FOOT_H 26
static int kl_new(uint32_t k, uint32_t sig)            /* piece k is not what is on the screen */
{
    if (!ui.force && sig == kd.loop[k])
        return 0;
    kd.loop[k] = sig;
    return 1;
}
static void kids_loop_draw(void)
{
    static const char *const SAY[5] = {"", "WAIT FOR 4", "GET READY", "PLAY NOW", "GOT IT"};
    const track_t *t = &trk[kl.trk];
    uint32_t st = klu.shown, role = kd_role(kl.trk), bars = kids_bars(t), len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), j;
    uint32_t left = st == KL_COUNT ? kids_count_left() : 0u, lit = (uint32_t)midi_lit(kl.trk);
    uint32_t some = !kids_loop_empty(kl.trk), idx = song.playing ? t->seq_idx : 0xFFFFu;
    uint16_t col = KR_COL[role], bg;
    if (ui.force) {                                    /* the BG between the pieces */
        lcd_fill(0, H_HEAD, 240, KL_CARD_Y - H_HEAD, T_BG);
        lcd_fill(0, KL_CARD_Y, 4, KL_CARD_H, T_BG);
        lcd_fill(4 + KB_RW, KL_CARD_Y, 240 - 4 - KB_RW, KL_CARD_H, T_BG);
        lcd_fill(0, KL_CARD_Y + KL_CARD_H, 240, KL_MID_Y - KL_CARD_Y - KL_CARD_H, T_BG);
        lcd_fill(0, KL_MID_Y + KL_MID_H, 240, KL_ROWS_Y - KL_MID_Y - KL_MID_H, T_BG);
        lcd_fill(0, KL_ROWS_Y + 4 * KL_ROW, 240, KL_FOOT_Y - KL_ROWS_Y - 4 * KL_ROW, T_BG);
        lcd_fill(0, KL_FOOT_Y + KL_FOOT_H, 240, 240 - KL_FOOT_Y - KL_FOOT_H, T_BG);
    }
    kd_head();
    if (kl_new(0, 1u + st + role * 8u + lit * 32u)) {
        kd_begin(KB_RW, KL_CARD_H);
        bg = ux_mix(T_BG, col, 22);                    /* (after kd_begin: in colour in GREY too) */
        cv_rrect(0, 0, KB_RW, KL_CARD_H, 8, col, T_BG);
        cv_rrect(2, 2, KB_RW - 4, KL_CARD_H - 4, 6, bg, col);
        kd_disc(8, (KL_CARD_H - KA_DISC_PX) / 2, lit ? T_TEXT : col, bg);
        kd_art(8 + (KA_DISC_PX - KA_TRK_L_PX) / 2, (KL_CARD_H - KA_TRK_L_PX) / 2, KA_TRK_L_PX, KA_TRK_L[role], T_BG,
               lit ? T_TEXT : col);
        cv_text_on(58, 4, &AF_S, KR_NAME[role], col, bg);
        cv_text_on(57, 15, &AF_L, SAY[st], T_TEXT, bg);
        kd_end(4, KL_CARD_Y);
    }
    if (kl_new(1, 1u + st + left * 8u + role * 64u + (st <= KL_COUNT ? some : 0u) * 256u)) {
        kd_begin(240, KL_MID_H);
        if (st == KL_REC) {
            int32_t w = text_w(&AF_M, "RECORDING") + 24, x = (232 - w) / 2;
            cv_rrect(4, 6, 232, 46, 10, K_RED, T_BG);
            cv_rrect(x, 21, 16, 16, 8, T_TEXT, K_RED);
            cv_text_on(x + 24, 6 + CAP_IN(M, 46), &AF_M, "RECORDING", T_TEXT, K_RED);
        } else if (st == KL_DONE) {
            static const khint_t H[3] = {{KC_REC, "ADD MORE"}, {KC_OCTDN, "TAKE IT BACK"}, {KC_OCTUP, "KEEP IT"}};
            for (j = 0; j < 3u; j++)
                cv_key_hint(58, 2 + (int32_t)j * 21, H[j].key, H[j].act, 1, T_BG);
        } else {
            for (j = 0; j < 4u; j++) {                 /* 4 3 2 1 */
                char d[2] = {(char)('4' - j), 0};
                int now = left == 4u - j, gone = left && left < 4u - j;
                uint16_t c = now ? col : T_SURF;
                cv_rrect(12 + (int32_t)j * 56, 0, 48, 44, 8, c, T_BG);
                cv_text_in(12 + (int32_t)j * 56, CAP_IN(L, 44), 48, &AF_L, d, now ? T_BG : gone ? T_DIM : T_TEXT, c);
            }
            cv_free_hint(some ? 56 : 88, 49, some ? "HOLD [REC] NEW LOOP" : "[REC] STOP", T_TEXT, T_BG, 170);
        }
        kd_end(0, KL_MID_Y);
    }
    if (kl_new(2, steps_hash(t) + idx * 7919u + len * 1299709u + role)) {
        kd_begin(240, 4 * KL_ROW);
        for (j = 0; j < 4u && j * 16u < len; j++)
            kd_steps(t, 26, 12, (int32_t)j * KL_ROW + 10, j * 16u, len, idx / 16u == j ? idx % 16u : 0xFFu, col, T_BG);
        kd_end(0, KL_ROWS_Y);
    }
    if (kl_new(3, 1u + (st == KL_REC) + bars * 2u)) {
        kd_begin(240, KL_FOOT_H);
        if (st == KL_REC) {
            cv_key_hint((240 - kh_ink(KC_REC, "STOP")) / 2, 6, KC_REC, "STOP", 1, T_BG);
        } else {
            static const char *const W[3] = {"SHORT", "MEDIUM", "LONG"};
            cv_key_hint(6, 6, KC_K1, "LOOP", 1, T_BG);
            for (j = 0; j < 3u; j++) {
                int on = bars == 1u << j;
                int32_t x = 62 + (int32_t)j * 59;
                cv_rrect(x, 2, 56, 22, 6, on ? KK_COL[0] : T_SURF, T_BG);
                cv_text_in(x, 2 + CAP_IN(S, 22), 56, &AF_S, W[j], on ? T_BG : T_TEXT, on ? KK_COL[0] : T_SURF);
            }
        }
        kd_end(0, KL_FOOT_Y);
    }
}

/* --------------------------------------------------------- start over --- */
/* kids_over.c: a card that says what is going on, and under it the bar that fills (the hold) or what the buttons do */
#define KO_CARD_Y 34
#define KO_CARD_H 82
#define KO_LOW_Y 124
#define KO_LOW_H 74
static void kids_over_draw(void)
{
    static const char *const SAY[3] = {"START OVER?", "KEEP HOLDING", "ALL NEW"};
    static const char *const MORE[3] = {"THIS SONG GOES AWAY", "TO START OVER", "MAKE A NEW SONG"};
    uint32_t st = ui.confirm ? KO_OFF : ko.st, ms = fm1_ms - ko.t0;   /* (KO_OFF: the question) */
    int32_t fill = (int32_t)((ms < KO_HOLD_MS ? ms : KO_HOLD_MS) * 200u / KO_HOLD_MS);
    uint16_t col = st == KO_NEW ? K_GREEN : K_RED;
    if (ui.force) {
        uint16_t bg;
        lcd_fill(0, H_HEAD, 240, KO_CARD_Y - H_HEAD, T_BG);
        lcd_fill(0, KO_CARD_Y, 4, KO_CARD_H, T_BG);
        lcd_fill(4 + KB_RW, KO_CARD_Y, 240 - 4 - KB_RW, KO_CARD_H, T_BG);
        lcd_fill(0, KO_CARD_Y + KO_CARD_H, 240, KO_LOW_Y - KO_CARD_Y - KO_CARD_H, T_BG);
        lcd_fill(0, KO_LOW_Y + KO_LOW_H, 240, 240 - KO_LOW_Y - KO_LOW_H, T_BG);
        kd_begin(KB_RW, KO_CARD_H);
        bg = ux_mix(T_BG, col, 22);
        cv_rrect(0, 0, KB_RW, KO_CARD_H, 8, col, T_BG);
        cv_rrect(2, 2, KB_RW - 4, KO_CARD_H - 4, 6, bg, col);
        kd_art((KB_RW - KA_TILE_PX) / 2, 6, KA_TILE_PX, st == KO_NEW ? KA_SONG[2] : KA_TILE[KT_OVER], col, bg);
        cv_text_in(0, 43, KB_RW, &AF_M, SAY[st], T_TEXT, bg);
        cv_text_in(0, 64, KB_RW, &AF_S, MORE[st], T_TEXT, bg);
        kd_end(4, KO_CARD_Y);
        if (st != KO_HOLD) {
            static const khint_t Q[3] = {{KC_OCTUP, "YES, START OVER"}, {KC_OCTDN, "NO, KEEP MY SONG"},
                                         {KC_PLAY, "GET OLD SONG BACK"}};
            static const khint_t N[3] = {{KC_OCTDN, "GET OLD SONG BACK"}, {KC_OCTUP, "GO"}, {KC_LFO, "SURPRISE ME"}};
            const khint_t *h = st == KO_NEW ? N : Q;
            uint32_t n = st == KO_NEW ? 3u : kids_song_kept() ? 3u : 2u, j;
            kd_begin(240, KO_LOW_H);
            for (j = 0; j < n; j++)
                cv_key_hint(46, 4 + (int32_t)j * 23, h[j].key, h[j].act, 1, T_BG);
            kd_end(0, KO_LOW_Y);
            kd_begin(240, 18);
            if (st == KO_OFF)
                cv_text_in(0, 2, 240, &AF_S, "SAVED SONGS STAY", T_MID, T_BG);
            kd_end(0, 212);
        }
    }
    kd_head();
    if (st == KO_HOLD && (ui.force || (uint32_t)fill != kd.over)) {
        kd.over = (uint32_t)fill;
        kd_begin(240, KO_LOW_H);
        cv_rrect(16, 8, 208, 28, 10, T_RAISE, T_BG);
        if (fill >= 12)
            cv_rrect(20, 12, fill, 20, 6, col, T_RAISE);
        cv_text_in(0, 48, 240, &AF_S, "LET GO TO STOP", T_TEXT, T_BG);
        kd_end(0, KO_LOW_Y);
    }
}

/* --------------------------------------------------------- my sounds --- */
/* kids_snd.c: the sound's card, its picture cut in coloured pieces (the ones that play filled), what the four knobs say */
#if FELUCCA_SLICE
#define KS_CARD_Y 28
#define KS_CARD_H 34
#define KS_WAVE_Y 66
#define KS_WAVE_H 92
#define KS_KNOB_Y 162
#define KS_KNOB_H 46
#define KS_X0 12                                       /* the picture: SP_COLS wide */
static int ks_new(uint32_t k, uint32_t sig)
{
    if (!ui.force && sig == kd.snd[k])
        return 0;
    kd.snd[k] = sig;
    return 1;
}
static void kids_snd_wave(const slc_src_t *s, uint32_t n, uint32_t lit)
{
    const int32_t top = 16, mid = 52, hh = 34;         /* the numbers, then the picture */
    int32_t free = -KS_X0;
    uint32_t j, a, b, st, c;
    if (!s) {
        cv_text_in(0, 14, 240, &AF_L, "EMPTY", T_MID, T_BG);
        cv_text_in(0, 48, 240, &AF_S, "SEND A SOUND HERE", T_TEXT, T_BG);
        cv_text_in(0, 64, 240, &AF_S, "FROM A COMPUTER", T_TEXT, T_BG);
        return;
    }
    slice_env_of(s, ks.pick == KS_BEAT ? 0u : ks.pick + 1u, 0, s->len);
    for (j = 0; j < n; j++) {
        uint16_t col = n == 1u ? K_PINK : KK_COL[j & 3u], fg = col;
        int32_t x0, x1;
        char d[4];
        if (ks.cut == KSC_WHOLE) {
            a = 0;
            b = s->len;
        } else
            slc_bounds(s, kids_snd_div(), j, &a, &b, &st);
        x0 = (int32_t)(a / 8u * SP_COLS / (s->len / 8u + 1u));
        x1 = (int32_t)(b / 8u * SP_COLS / (s->len / 8u + 1u));
        if (b >= s->len)
            x1 = SP_COLS;
        if ((lit >> j) & 1u) {
            fg = T_BG;
            cv_rect(KS_X0 + x0, top, x1 - x0, 2 * hh + 4, col);
        }
        for (c = (uint32_t)x0; c < (uint32_t)x1; c++) {
            int32_t lo = sp.lo[c] * hh / 64, hi = sp.hi[c] * hh / 64;
            if (ks.back && ks.cut != KSC_WHOLE) {      /* BACKWARD: each piece the other way round */
                uint32_t r = (uint32_t)(x0 + x1 - 1) - c;
                lo = sp.lo[r] * hh / 64;
                hi = sp.hi[r] * hh / 64;
            }
            cv_rect(KS_X0 + (int32_t)c, mid - hi, 1, hi - lo + 1, fg);
        }
        if (j)
            cv_rect(KS_X0 + x0, top, 1, 2 * hh + 4, T_MID);
        fmt_int(d, (int32_t)j + 1);
        x0 += (x1 - x0 - text_w(&AF_S, d)) / 2;        /* its number over it, where there is room after the last one */
        if (n > 1u && x0 >= free) {
            cv_text_on(KS_X0 + x0, 2, &AF_S, d, (lit >> j) & 1u ? T_TEXT : col, T_BG);
            free = x0 + text_w(&AF_S, d) + 4;
        }
    }
}
static void kids_snd_draw(void)
{
    static const char *const W[4] = {"SOUND", "CUT", "KEYS", "FLIP"};
    static const char *const PICK[4] = {"1", "2", "3", "BEAT"};
    static const char *const CUT[6] = {"WHOLE", "4", "8", "16", "HITS", "MINE"};
    static const char *const HOW[3] = {"TAP", "HOLD", "AGAIN"};
    static const char *const BACK[2] = {"OFF", "ON"};
    static const khint_t H[3] = {{KC_OCTDN, "GO BACK"}, {KC_OCTUP, "KEEP"}, {KC_REC, "LOOP"}};
    const slc_src_t *s = kids_snd_src();
    uint32_t n = kids_snd_pieces(), lit = s ? kids_snd_lit() : 0u, role = kd_role(ks.trk), j, a, b, st;
    uint32_t sig = 1u + ks.pick + ks.cut * 4u + ks.how * 32u + ks.back * 128u + (s != 0) * 256u + smp_user_gen * 512u;
    if (ui.force) {
        lcd_fill(0, H_HEAD, 240, KS_CARD_Y - H_HEAD, T_BG);
        lcd_fill(0, KS_CARD_Y, 4, KS_CARD_H, T_BG);
        lcd_fill(4 + KB_RW, KS_CARD_Y, 240 - 4 - KB_RW, KS_CARD_H, T_BG);
        lcd_fill(0, KS_CARD_Y + KS_CARD_H, 240, KS_WAVE_Y - KS_CARD_Y - KS_CARD_H, T_BG);
        lcd_fill(0, KS_WAVE_Y + KS_WAVE_H, 240, KS_KNOB_Y - KS_WAVE_Y - KS_WAVE_H, T_BG);
        lcd_fill(0, KS_KNOB_Y + KS_KNOB_H, 240, 240 - KS_KNOB_Y - KS_KNOB_H, T_BG);
    }
    kd_head();
    if (ks_new(3, 1u + (s != 0))) {
        kd_begin(240, 24);
        cv_key_row(6, 234, 4, H, 3, s ? 7u : 1u, T_BG);
        kd_end(0, 212);
    }
    if (ks_new(0, sig + role * 0x1000000u)) {
        uint16_t col = KR_COL[role], bg;
        char nm[9] = {0};
        kd_begin(KB_RW, KS_CARD_H);
        bg = ux_mix(T_BG, col, 22);
        cv_rrect(0, 0, KB_RW, KS_CARD_H, 8, col, T_BG);
        cv_rrect(2, 2, KB_RW - 4, KS_CARD_H - 4, 6, bg, col);
        kd_art(8, (KS_CARD_H - KA_TRK_S_PX) / 2, KA_TRK_S_PX, KA_TRK_S[role], col, bg);
        cv_text_on(34, 4, &AF_S, "MY SOUNDS", col, bg);
        if (s && ks.pick != KS_BEAT) {                 /* the name it was sent with */
            const smp_user_hdr_t *h = (const smp_user_hdr_t *)smp_user_xip(ks.pick);
            for (j = 0; j < 8u; j++)
                nm[j] = h->name[j] >= 32 && h->name[j] < 127 ? h->name[j] : 0;
        }
        cv_free_text(34, 17, &AF_S, nm[0] ? nm : ks.pick == KS_BEAT ? "BEAT" : s ? "NO NAME" : "NOTHING HERE YET", T_TEXT, bg, s ? 100 : 190);
        cv_text_r(KB_RW - 9, 4, &AF_S, !s ? "" : ks.cut == KSC_WHOLE ? "ALL THE KEYS" : "WHITE KEYS", T_TEXT, bg);
        cv_text_r(KB_RW - 9, 17, &AF_S, !s ? "" : ks.cut == KSC_WHOLE ? "HIGH AND LOW" : "A PIECE EACH", T_TEXT, bg);
        kd_end(4, KS_CARD_Y);
    }
    sig = sig * 31u + lit * 7919u;
    for (j = 0; ks.cut != KSC_WHOLE && j < n; j++) {
        slc_bounds(s, kids_snd_div(), j, &a, &b, &st);
        sig = (sig ^ b) * 16777619u;
    }
    if (ks_new(1, sig)) {
        kd_begin(240, KS_WAVE_H);
        kids_snd_wave(s, n, lit);
        kd_end(0, KS_WAVE_Y);
    }
    if (ks_new(2, 1u + ks.pick + ks.cut * 4u + ks.how * 32u + ks.back * 128u + (s != 0) * 256u)) {
        kd_begin(240, KS_KNOB_H);
        for (j = 0; j < 4u; j++) {
            const char *v = j == 0u ? PICK[ks.pick & 3u] : j == 1u ? CUT[ks.cut % 6u] : j == 2u ? HOW[ks.how % 3u] : BACK[ks.back & 1u];
            int on = j == 0u || (s && (j == 1u || ks.cut != KSC_WHOLE));
            int32_t x = CARD_X(j);
            cv_rrect(x, 0, CARD_W, KS_KNOB_H, 6, T_SURF, T_BG);
            cv_text_in(x, 5, CARD_W, &AF_S, W[j], on ? KK_COL[j] : T_DIM, T_SURF);
            if (on)
                cv_text_in(x, text_w(&AF_M, v) <= CARD_W - 4 ? 23 : 25, CARD_W, text_w(&AF_M, v) <= CARD_W - 4 ? &AF_M : &AF_S,
                           v, T_TEXT, T_SURF);
            else
                cv_text_in(x, 23, CARD_W, &AF_M, "-", T_DIM, T_SURF);
        }
        kd_end(0, KS_KNOB_Y);
    }
}
#endif

#include "kids_set_draw.c"                             /* what the tiles open */

/* ------------------------------------------------------------ the tiles --- */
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
