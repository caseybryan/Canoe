/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: draws what the HOME tiles open (kids_set.c). Included by kids_draw.c. Each piece is drawn when it changes. */
static const uint16_t KW_COL[KW_PICS] = {K_ORANGE, K_RED, K_GOLD, K_PINK, K_GOLD, K_BLUE, K_PURPLE, K_TEAL};
static int kw_new(uint32_t k, uint32_t sig)
{
    if (!ui.force && sig == kd.set[k])
        return 0;
    kd.set[k] = sig;
    return 1;
}
static void kw_art(int32_t x, int32_t y, uint32_t pic, uint16_t fg, uint16_t bg)   /* a song's picture */
{
    kd_art(x, y, KA_TILE_PX, pic < KW_PICS ? KA_SONG[pic] : KA_TILE[KT_SONGS], fg, bg);
}
/* a card across the screen: a picture, a word and a line under it */
#define KW_CARD_Y 28
#define KW_CARD_H 62
static void kw_card(const uint8_t *art, uint16_t col, const char *top, const char *word, const char *say, uint32_t hearts)
{
    uint16_t bg;
    int32_t x, r;
    kd_begin(KB_RW, KW_CARD_H);
    bg = ux_mix(T_BG, col, 22);
    cv_rrect(0, 0, KB_RW, KW_CARD_H, 8, col, T_BG);
    cv_rrect(2, 2, KB_RW - 4, KW_CARD_H - 4, 6, bg, col);
    kd_art(11, (KW_CARD_H - KA_TILE_PX) / 2, KA_TILE_PX, art, col, bg);
    cv_text_on(59, 4, &AF_S, top, col, bg);
    cv_text_on(58, 15, &AF_L, word, T_TEXT, bg);
    cv_text_on(59, 46, &AF_S, say, T_TEXT, bg);
    for (x = KB_RW - 22; hearts--; x -= 16) {          /* COPY ME: the hearts left */
        cv_rrect(x, 5, 7, 7, 3, K_RED, bg);
        cv_rrect(x + 6, 5, 7, 7, 3, K_RED, bg);
        for (r = 0; r < 6; r++)
            cv_rect(x + 1 + r, 9 + r, 11 - 2 * r, 1, K_RED);
    }
    kd_end(4, KW_CARD_Y);
}
static void kw_foot(const khint_t *h, uint32_t n)
{
    if (!ui.force)
        return;
    kd_begin(240, 24);
    cv_key_row(8, 232, 4, h, n, 7u, T_BG);
    kd_end(0, 212);
}

/* the four places: a card each, the picked one framed */
#define KW_W 114
#define KW_H 78
static void kw_songs_draw(void)
{
    static const khint_t SV[3] = {{KC_SELECT, "PLACE"}, {KC_K1, "PICTURE"}, {KC_OCTUP, "SAVE"}};
    static const khint_t OP[3] = {{KC_SELECT, "PICK"}, {KC_OCTUP, "OPEN"}, {KC_OCTDN, "BACK"}};
    int sv = kw.open == KW_SAVE;
    uint32_t i, cur = proj_cur_slot();
    char own[13];
    project_cur_name(own);
    if (kw_new(4, 1u + sv)) {
        kd_begin(240, 18);
        cv_text_in(0, 3, 240, &AF_S, sv ? "PICK A PLACE FOR YOUR SONG" : "PICK A SONG TO OPEN", T_TEXT, T_BG);
        kd_end(0, 26);
    }
    for (i = 0; i < 4u; i++) {
        int on = i == kw.slot, put = sv && on;         /* put: the song as it would be saved there */
        uint32_t used = kw.used[i], pic = put ? kw.pic : kw.pics[i];
        const char *nm = pic < KW_PICS ? KW_PIC[pic] : put && own[0] ? own : !put && used && kw.name[i][0] ? kw.name[i] : "MY SONG";
        uint16_t col = pic < KW_PICS ? KW_COL[pic] : K_TEAL, bg;
        char d[2] = {(char)('1' + i), 0};
        int has = put || used;
        if (!kw_new(i, str_hash(1u + (uint32_t)on + (uint32_t)put * 2u + used * 4u + pic * 8u + (cur == i) * 4096u, nm)))
            continue;
        kd_begin(KW_W, KW_H);
        bg = on ? ux_mix(T_BG, has ? col : T_MID, 22) : T_SURF;
        cv_rrect(0, 0, KW_W, KW_H, 8, on ? (has ? col : T_TEXT) : T_SURF, T_BG);
        if (on)
            cv_rrect(3, 3, KW_W - 6, KW_H - 6, 6, bg, has ? col : T_TEXT);
        cv_text_on(8, 7, &AF_S, d, T_MID, bg);
        if (has)
            kw_art((KW_W - KA_TILE_PX) / 2, 14, pic, col, bg);
        if (cur == i && used)                          /* the song that is playing now came from here */
            cv_text_r(KW_W - 8, 7, &AF_S, "NOW", K_GREEN, bg);
        if (has)
            cv_free_text(8 + clamp((KW_W - 16 - text_w(&AF_S, nm)) / 2, 0, KW_W), 57, &AF_S, nm, T_TEXT, bg, KW_W - 16);
        else
            cv_text_in(0, 33, KW_W, &AF_S, "EMPTY", T_MID, bg);
        kd_end(4u + (i & 1u) * (KW_W + 4u), 46u + (i >> 1) * (KW_H + 4u));
    }
    kw_foot(sv ? SV : OP, 3);
}
static void kw_ask_draw(void)
{
    static const khint_t S[2] = {{KC_OCTUP, "YES, SAVE HERE"}, {KC_OCTDN, "NO, GO BACK"}};
    static const khint_t O[3] = {{KC_OCTUP, "YES, OPEN IT"}, {KC_OCTDN, "NO, GO BACK"}, {KC_SAVE, "SAVE THIS ONE FIRST"}};
    int sv = kw.open == KW_SAVE;
    uint32_t j, pic = kw.pics[kw.slot];
    uint16_t bg;
    char q[24];
    if (!ui.force)
        return;
    kd_begin(KB_RW, KO_CARD_H);
    bg = ux_mix(T_BG, K_RED, 22);
    cv_rrect(0, 0, KB_RW, KO_CARD_H, 8, K_RED, T_BG);
    cv_rrect(2, 2, KB_RW - 4, KO_CARD_H - 4, 6, bg, K_RED);
    kw_art((KB_RW - KA_TILE_PX) / 2, 6, pic, pic < KW_PICS ? KW_COL[pic] : K_TEAL, bg);
    str_cpy(q, sv ? "SAVE OVER " : "OPEN ", sizeof q);
    str_cpy(q + str_len(q), pic < KW_PICS ? KW_PIC[pic] : sv ? "THIS ONE" : "THIS SONG", sizeof q - str_len(q) - 1u);
    str_cpy(q + str_len(q), "?", 2);
    cv_text_in(0, 43, KB_RW, &AF_M, q, T_TEXT, bg);
    cv_text_in(0, 64, KB_RW, &AF_S, sv ? "THE SONG IN THERE GOES AWAY" : "THIS SONG IS NOT SAVED YET", T_TEXT, bg);
    kd_end(4, KO_CARD_Y);
    kd_begin(240, KO_LOW_H);
    for (j = 0; j < (sv ? 2u : 3u); j++)
        cv_key_hint(52, 4 + (int32_t)j * 23, sv ? S[j].key : O[j].key, sv ? S[j].act : O[j].act, 1, T_BG);
    kd_end(0, KO_LOW_Y);
}

/* a knob's bar: its word, a bar, and what each end is */
static void kw_bar(int32_t y, uint32_t key, const char *w, const char *lo, const char *hi, int32_t v, int32_t max, uint16_t col)
{
    int32_t f = v * 220 / max;
    kd_begin(240, 50);
    cv_key_hint(8, 0, key, w, 1, T_BG);
    cv_rrect(6, 18, 228, 14, 7, T_RAISE, T_BG);
    if (f > 0)
        cv_rrect(10, 21, f < 8 ? 8 : f, 8, 4, col, T_RAISE);
    cv_text_on(8, 35, &AF_S, lo, T_MID, T_BG);
    cv_text_r(232, 35, &AF_S, hi, T_MID, T_BG);
    kd_end(0, (uint32_t)y);
}
static const khint_t KW_KEEP[2] = {{KC_OCTDN, "PUT IT BACK"}, {KC_OCTUP, "KEEP"}};
static void kw_speed_draw(void)
{
    int32_t v = song.g[G_BPM], sw = song.g[G_SWING];
    uint32_t ext = song.g[G_CLOCK] != 0;
    if (kw_new(0, 1u + (uint32_t)v * 2u + ext)) {
        char b[24];
        fmt_int(b, v);
        str_cpy(b + str_len(b), " BEATS A MINUTE", sizeof b - str_len(b));
        kw_card(KA_TILE[KT_SPEED], K_GREEN, "SPEED",
                ext ? "FOLLOW" : v < 70 ? "SLEEPY" : v < 100 ? "SLOW" : v < 135 ? "MEDIUM" : v < 175 ? "FAST" : "SUPER FAST",
                ext ? "ANOTHER BOX SETS IT" : b, 0);
    }
    if (kw_new(2, 1u + (uint32_t)v))
        kw_bar(98, KC_K1, "SPEED", "SLOW", "FAST", v - GP[G_BPM].min, GP[G_BPM].max - GP[G_BPM].min, K_GREEN);
    if (kw_new(3, 1u + (uint32_t)sw))
        kw_bar(155, KC_K2, "BOUNCE", "STRAIGHT", "BOUNCY", sw, GP[G_SWING].max, K_GOLD);
    kw_foot(KW_KEEP, 2);
}
static void kw_notes_draw(void)
{
    const track_t *t = TSEL;
    uint32_t n = kw_notes_now(), own = n >= KW_NOTES_N, mask = scale_mask(t), k, pass, w;
    uint16_t col = own ? K_TEAL : KW_COL[KW_SCL[n].pic];
    if (kw_new(0, 1u + n))
        kw_card(own ? KA_TILE[KT_NOTES] : KA_SONG[KW_SCL[n].pic], col, "NOTES", own ? "A MIX" : KW_SCL[n].name,
                own ? "TURN KNOB 1 TO PICK" : KW_SCL[n].say, 0);
    if (kw_new(1, 1u + mask + (uint32_t)t->p[P_ROOT] * 65536u + n * 0x1000000u)) {   /* the FM-1's 27 keys, the notes in colour */
        kd_begin(240, 74);
        for (pass = 0; pass < 2u; pass++)              /* the white ones, then the black ones over them */
            for (w = 0, k = 0; k < 27u; k++) {
                int in = (int)((mask >> ((53u + k - (uint32_t)t->p[P_ROOT] + 12u) % 12u)) & 1u);
                int32_t x = 8 + (int32_t)w * 14;
                if (!key_black(k)) {
                    if (!pass)
                        cv_rrect(x, 4, 13, 66, 3, in ? col : T_RAISE, T_BG);
                    w++;
                } else if (pass) {
                    cv_rect(x - 6, 4, 11, 40, T_BG);
                    cv_rect(x - 4, 4, 7, 38, in ? col : T_RAISE);
                }
            }
        kd_end(0, 92);
    }
    if (kw_new(2, 1u + n)) {
        kd_begin(240, 36);
        cv_key_hint((240 - kh_ink(KC_K1, "PICK")) / 2, 0, KC_K1, "PICK", 1, T_BG);
        for (k = 0; k < KW_NOTES_N; k++)               /* which of them it is */
            cv_rrect(62 + (int32_t)k * 18, 22, 8, 8, 4, k == n ? col : T_RAISE, T_BG);
        kd_end(0, 172);
    }
    kw_foot(KW_KEEP, 2);
}
static void kw_loud_draw(void)
{
    uint32_t i, c;
    for (i = 0; i < 4u; i++) {
        const track_t *t = &trk[c = kids_nth(i)];
        uint32_t role = kd_role(c), stop = (kp.want >> c) & 1u, off = stop || t->p[P_MUTE] || !t->p[P_LEVEL], lit = (uint32_t)midi_lit(c);
        int32_t h = t->p[P_LEVEL] * 92 / 127;
        uint16_t col = off ? T_MID : KR_COL[role];
        static const uint8_t K[4] = {KC_K1, KC_K2, KC_K3, KC_K4};
        if (!kw_new(i, 1u + (uint32_t)h + off * 128u + role * 256u + lit * 1024u + stop * 2048u))
            continue;
        kd_begin(CARD_W, 182);
        cv_rrect(0, 0, CARD_W, 182, 8, T_SURF, T_BG);
        kd_art((CARD_W - KA_TRK_L_PX) / 2, 6, KA_TRK_L_PX, KA_TRK_L[role], lit && !off ? T_TEXT : col, T_SURF);
        cv_text_in(0, 36, CARD_W, &AF_S, stop ? "STOPPED" : off ? "QUIET" : KR_NAME[role], T_TEXT, T_SURF);
        cv_rrect(15, 54, 27, 100, 8, T_RAISE, T_SURF);
        if (h)
            cv_rrect(19, 58 + 92 - (h < 8 ? 8 : h), 19, h < 8 ? 8 : h, 4, col, T_RAISE);
        cv_key_hint((CARD_W - kh_ink(K[i], "")) / 2, 161, K[i], "", 1, T_SURF);
        kd_end((uint32_t)CARD_X(i), 27);
    }
    kw_foot(KW_KEEP, 2);
}
/* SILLY VOICES: a face that sings (its mouth opens when the part sounds), and which of the voices it is */
static const char *const KY_NAME[SV_N] = {"NORMAL", "TINY", "GIANT", "ROBOT", "DIVER"};
static void kw_silly_draw(void)
{
    static const char *const SAY[SV_N] = {"THE SOUND AS IT IS", "LIKE A MOUSE", "BIG AND DEEP", "BEEP BOOP", "UNDER WATER"};
    static const khint_t H[3] = {{KC_OCTDN, "BACK"}, {KC_SELECT, "PART"}, {KC_OCTUP, "KEEP"}};
    static const uint8_t PIC[SV_N] = {4, 0, 7, 1, 5};
    static const uint8_t F[SV_N][4] = {{76, 76, 38, 6}, {40, 36, 18, 4}, {168, 92, 30, 10}, {88, 66, 6, 7}, {76, 76, 38, 9}};
    uint32_t v = silly_of(TSEL), role = kd_role(song.sel), lit = 0, i;
    uint16_t col = KW_COL[PIC[v]];
    int32_t w = F[v][0], h = F[v][1], e = F[v][3], x = 120 - w / 2, y = 92 - h, m;   /* e: half an eye */
    for (i = 0; i < NVOICE; i++)
        lit |= TSEL->v[i].active;
    m = lit ? 2 * e : 4;
    if (kw_new(0, 1u + v + role * 8u))
        kw_card(KA_SONG[PIC[v]], col, KR_NAME[role], KY_NAME[v], SAY[v], 0);
    if (kw_new(1, 1u + v + lit * 8u)) {
        kd_begin(240, 92);
        if (v == SV_ROBOT) {                           /* its antenna, its ears */
            cv_rect(118, y - 14, 4, 14, col);
            cv_rrect(114, y - 22, 12, 12, 6, lit ? T_TEXT : col, T_BG);
            cv_rrect(x - 10, y + 20, w + 20, 24, 4, T_MID, T_BG);
        }
        for (i = 0; v == SV_WATER && i < 5u; i++)      /* bubbles, higher while it sings */
            cv_rrect(180 + (int32_t)(i * 5u % 3u) * 9, 72 - (int32_t)(i * 15u + lit * 8u), 6 + (int32_t)i, 6 + (int32_t)i, 5, col, T_BG);
        cv_rrect(x, y, w, h, F[v][2], col, T_BG);
        for (i = 0; i < 2u; i++) {
            int32_t c = 120 + (i ? w / 5 : -w / 5);
            cv_rrect(c - e, y + h / 3 - e, 2 * e, 2 * e, v == SV_ROBOT ? 1 : e, T_TEXT, col);
            cv_rrect(c - e / 2, y + h / 3 - e / 2, e, e, e / 2, T_BG, T_TEXT);
        }
        cv_rrect(120 - w / 5, y + h * 3 / 4 - m / 2, w / 5 * 2, m, v == SV_ROBOT ? 1 : m / 2, T_BG, col);
        kd_end(0, 94);
    }
    if (kw_new(2, 1u + v)) {
        kd_begin(240, 20);
        cv_key_hint(48, 2, KC_K1, "VOICE", 1, T_BG);
        for (i = 0; i < SV_N; i++)
            cv_rrect(120 + (int32_t)i * 18, 6, 8, 8, 4, i == v ? col : T_RAISE, T_BG);
        kd_end(0, 190);
    }
    kw_foot(H, 3);
}
/* the FM-1's keys along the bottom, each four white ones in their colour (per: 2, each two) */
#define KP_KEYS_Y 160
static void kw_keys(const uint16_t *c, uint32_t per)
{
    uint32_t k, w, pass;
    kd_begin(240, 46);
    for (pass = 0; pass < 2u; pass++)                  /* the white ones, then the black ones over them */
        for (w = 0, k = 0; k < 27u; k++) {
            int32_t x = CARD_X((w / 4u) & 3u) + (int32_t)(w & 3u) * 14 + 1;
            if (!key_black(k)) {
                if (!pass)
                    cv_rrect(x, 0, 13, 44, 3, c[(w & 15u) / per], T_BG);
                w++;
            } else if (pass)
                cv_rect(x - 5 - (w % 4u ? 0 : 2), 0, 9, 26, T_BG);
        }
    kd_end(0, KP_KEYS_Y);
}
/* SURPRISE ME looks the same: a frame round who LFO is for, and which surprise each part plays.
 * STOP AND GO: a column a part, its picture, the 16 steps of its loop that go by (stopped too: it keeps the time) and what
 * it does; under them the FM-1's keys, each four in the colour of the part they stop and start */
#define KP_Y 28
#define KP_H 128
static void kw_parts_draw(void)
{
    static const khint_t H[3] = {{KC_OCTDN, "BACK"}, {KC_GLO, "VERSE"}, {KC_OCTUP, "ALL"}};
    static const khint_t N[3] = {{KC_OCTDN, "BACK"}, {KC_LFO, "ANOTHER"}, {KC_OCTUP, "KEEP"}};
    uint32_t i, j, keys = 1u, sup = kw.open == KW_NEW;
    for (i = 0; i < 4u; i++) {
        uint32_t c = kids_nth(i), role = kd_role(c), some = !kids_loop_empty(c), on = some && kids_part_on(c);
        uint32_t num = sup && kn.sig[c] == kn_sig(c) ? kn.n[c] : 0u;
        char b[8] = "NEW ";
        const track_t *t = &trk[c];
        const step_t *s = seq_steps(t);
        uint32_t wait = sup ? kn.all || c == song.sel : some && song.playing && (((kp.want ^ kp.out) >> c) & 1u), lit = on && midi_lit(c);
        uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pg = song.playing ? t->seq_idx / 16u * 16u : 0u;
        uint32_t ph = song.playing && some ? t->seq_idx % 16u : 16u;
        uint16_t col = on ? KR_COL[role] : T_MID, bg;
        if (pg >= len)
            pg = 0;
        keys = keys * 64u + role * 4u + some * 2u + on;
        if (!kw_new(i, (1u + role + some * 4u + on * 8u + wait * 16u + lit * 32u + song.playing * 64u + ph * 128u) * 31u +
                           steps_hash(t) * 7919u + pg * 104729u + len * 1299709u + (num + sup * 128u) * 15485863u))
            continue;
        fmt_int(b + 4, (int32_t)num);
        kd_begin(CARD_W, KP_H);
        bg = on ? ux_mix(T_BG, col, 22) : T_SURF;
        cv_rrect(0, 0, CARD_W, KP_H, 8, wait ? T_TEXT : on ? col : T_SURF, T_BG);
        cv_rrect(2, 2, CARD_W - 4, KP_H - 4, 6, bg, wait ? T_TEXT : on ? col : T_SURF);
        kd_disc((CARD_W - KA_DISC_PX) / 2, 6, lit ? T_TEXT : on ? col : T_RAISE, bg);
        kd_art((CARD_W - KA_TRK_L_PX) / 2, 6 + (KA_DISC_PX - KA_TRK_L_PX) / 2, KA_TRK_L_PX, KA_TRK_L[role], on ? T_BG : T_MID,
               lit ? T_TEXT : on ? col : T_RAISE);
        cv_text_in(0, 51, CARD_W, &AF_S, KR_NAME[role], some ? T_TEXT : T_MID, bg);
        for (j = 0; j < 16u; j++) {
            int hit = pg + j < len && step_on(&s[pg + j]);
            cv_rrect(8 + (int32_t)(j & 3u) * 11, 66 + (int32_t)(j >> 2) * 11, 8, 8, 2, j == ph ? T_TEXT : hit ? col : T_RAISE, bg);
        }
        cv_text_in(0, 112, CARD_W, &AF_S, num ? b : !some ? "EMPTY" : !on ? "STOPPED" : sup ? "YOURS" : song.playing ? "PLAYING" : "READY",
                   on ? T_TEXT : T_MID, bg);
        kd_end((uint32_t)CARD_X(i), KP_Y);
    }
    if (kw_new(4, keys)) {
        uint16_t col[4];
        for (i = 0; i < 4u; i++) {
            uint32_t c = kids_nth(i);
            col[i] = kids_loop_empty(c) ? T_SURF : kids_part_on(c) ? KR_COL[kd_role(c)] : T_RAISE;
        }
        kw_keys(col, 4);
    }
    kw_foot(sup ? N : H, 3);
}
/* BEAT FILL: a card each four keys, a bar over each key, higher the wilder; the one held is bright, and named */
static void kw_fill_draw(void)
{
    static const khint_t H[3] = {{KC_OCTDN, "BACK"}, {KC_KEYS, "HOLD"}, {0, 0}};
    static const char *const NAME[4] = {"ROLL", "SMASH", "STUTTER", "ALONE"};
    static const char *const SAY[3][5] = {{"SLOW", "QUICK", "FAST", "CRAZY", "FASTER"}, {"TOMS", "ROCK", "CLAPS", "WILD"},
                                          {"SLOW", "QUICK", "FAST", "REWIND"}};
    static const uint16_t COL[4] = {K_ORANGE, K_RED, K_GREEN, K_BLUE};
    uint32_t i, j, drums = kids_drum_track() < NTRK, roles = 0;
    for (j = 0; j < 4u; j++)
        roles = roles * 4u + kd_role(kids_nth(j));
    for (i = 0; i < 4u; i++) {
        uint32_t key = kfu.key[i], ok = i > 1u || drums;
        uint16_t col = ok ? COL[i] : T_MID, bg;
        if (!kw_new(i, 1u + key + ok * 8u + roles * 16u))
            continue;
        kd_begin(CARD_W, KP_H);
        bg = key ? ux_mix(T_BG, col, 45) : ux_mix(T_BG, col, 22);
        cv_rrect(0, 0, CARD_W, KP_H, 8, key ? T_TEXT : col, T_BG);
        cv_rrect(2, 2, CARD_W - 4, KP_H - 4, 6, bg, key ? T_TEXT : col);
        if (i)
            kd_art((CARD_W - KA_TILE_PX) / 2, 7, KA_TILE_PX, i == 1u ? KA_SONG[2] : i == 2u ? KA_TILE[KT_SPEED] : KA_SONG[7],
                   key ? T_TEXT : col, bg);
        else
            kd_art((CARD_W - KA_TRK_L_PX) / 2, 12, KA_TRK_L_PX, KA_TRK_L[KR_DRUMS], key ? T_TEXT : col, bg);
        cv_text_in(0, 48, CARD_W, &AF_S, NAME[i], T_TEXT, bg);
        for (j = 0; j < 4u; j++) {
            int32_t h = i == 1u || i == 3u ? 22 : 10 + 8 * (int32_t)j;
            uint16_t c = i == 3u ? KR_COL[(roles >> (6u - 2u * j)) & 3u] : col;
            cv_rrect(5 + (int32_t)j * 12, 104 - h, 10, h, 3, key == j + 1u || key == KF_BUILD ? T_TEXT : c, bg);
        }
        cv_text_in(0, 110, CARD_W, &AF_S, !key ? "HOLD" : i == 3u ? KR_NAME[(roles >> (8u - 2u * key)) & 3u] : SAY[i][key - 1u],
                   key ? T_TEXT : T_MID, bg);
        kd_end((uint32_t)CARD_X(i), KP_Y);
    }
    if (ui.force)
        kw_keys(COL, 4);
    kw_foot(H, 2);
}
/* COPY ME: whose turn it is and how it goes, the pads (the one that sounds is white), and the keys under them */
static void kw_copy_draw(void)
{
    static const uint16_t COL[8] = {K_RED, K_ORANGE, K_GOLD, K_GREEN, K_TEAL, K_BLUE, K_PURPLE, K_PINK};
    static const uint8_t FOUR[4] = {0, 2, 3, 5};
    static const char *const LV[3] = {"EASY", "HARD", "2 PLAYERS"};
    uint32_t i, n = kids_copy_pads(), st = kc.st, turn = st == KCS_TURN, two = kc.lv == 2u, hearts = kc.hearts[kc.who];
    uint32_t over = st == KCS_OVER, win = over && hearts, lost = over && !hearts, held = kc_held(), keys = n;
    const char *who = kc.who ^ (two && lost) ? "PLAYER 2" : "PLAYER 1", *say;   /* (lost: the other one) */
    const khint_t H[3] = {{KC_OCTDN, "BACK"}, {KC_SELECT, "LEVEL"}, {KC_OCTUP, over ? "AGAIN" : "HEAR"}};
    uint16_t key[8];
    char b[32];
    if (kw_new(0, 1u + st + kc.lv * 8u + kc.who * 32u + hearts * 64u + kc.n * 256u + (turn ? kc.at : 0u) * 16384u)) {
        str_cpy(b, over ? "YOU COPIED " : turn ? "NOTE " : "NOTES: ", sizeof b);
        fmt_int(b + str_len(b), (int32_t)(turn ? kc.at + 1u : kc.n - lost));
        if (turn || (over && !two)) {
            str_cpy(b + str_len(b), turn ? " OF " : "  BEST ", sizeof b - str_len(b));
            fmt_int(b + str_len(b), turn ? kc.n : kc.best[kc.lv]);
        }
        say = st == KCS_MISS ? "IT WAS THE WHITE ONE" : !two || win ? b : st == KCS_SHOW ? (kc.who ? "THEN PLAYER 2" : "THEN PLAYER 1") :
              st == KCS_ADD ? "NOW ADD A NOTE" : st == KCS_PASS ? "GET READY" : over ? "WINS THE GAME" : b;
        kw_card(KA_SONG[over ? 2 : 1], st == KCS_MISS ? K_RED : st == KCS_GOOD || over ? K_GOLD : st == KCS_SHOW ? K_BLUE : K_GREEN,
                LV[kc.lv], st == KCS_MISS ? "OOPS" : win ? "ALL OF IT" : st == KCS_SHOW ? "LISTEN" : st == KCS_GOOD ? "YES" :
                two ? who : over ? "WELL DONE" : "YOUR TURN", say, hearts);
    }
    for (i = 0; i < n; i++) {
        uint16_t col = COL[n == 4u ? FOUR[i] : i];
        int on = st == KCS_SHOW ? kc.lit == i + 1u : st == KCS_GOOD || (st == KCS_MISS && kc.seq[kc.at] == i) || ((held >> i) & 1u);
        key[i] = on ? T_TEXT : col;
        keys = keys * 2u + (uint32_t)on;
        if (!kw_new(1u + i, 1u + n * 2u + (uint32_t)on))
            continue;
        kd_begin(n == 4u ? CARD_W : 28u, 60);
        cv_rrect(0, 0, n == 4u ? CARD_W : 28, 60, 8, key[i], T_BG);
        kd_end((uint32_t)(n == 4u ? CARD_X(i) : CARD_X(i / 2u) + (int32_t)(i & 1u) * 29), 95);
    }
    if (kw_new(9, keys))
        kw_keys(key, 16u / n);
    kw_foot(H, 3);
}
/* VERSE AND CHORUS: a card each, with its four loops small (16 steps of each); the one that plays is framed and bright */
static void kw_verse_draw(void)
{
    static const khint_t H[3] = {{KC_OCTDN, "BACK"}, {KC_GLO, "PARTS"}, {KC_OCTUP, "COPY"}};
    uint32_t s, i, j;
    for (s = 0; s < 2u; s++) {
        uint32_t cur = s == kv.cur, wait = !cur && s == kv.want, has = !s || kv.on, stop = cur ? kp.want : kv.out;
        uint32_t sig = (1u + cur + wait * 2u + has * 4u + song.playing * 8u + stop * 16u) * 31u;
        uint16_t col = has ? KV_COL[s] : T_MID, bg;
        for (i = 0; has && i < 4u; i++) {
            uint32_t c = kids_nth(i);
            sig = fnv(sig, kids_verse_steps(c, s), 32u * sizeof(step_t)) + kids_verse_len(c, s) * 7919u + kd_role(c) * 31u +
                  (cur && song.playing ? trk[c].seq_idx + 1u : 0u) * 104729u + (uint32_t)trk[c].p[P_MUTE];
        }
        if (!kw_new(s, sig))
            continue;
        kd_begin(KW_W, KP_H);
        bg = cur ? ux_mix(T_BG, col, 22) : T_SURF;
        cv_rrect(0, 0, KW_W, KP_H, 8, wait ? T_TEXT : cur ? col : T_SURF, T_BG);
        cv_rrect(2, 2, KW_W - 4, KP_H - 4, 6, bg, wait ? T_TEXT : cur ? col : T_SURF);
        cv_text_in(0, 7, KW_W, &AF_M, KV_NAME[s], cur || wait ? T_TEXT : col, bg);
        for (i = 0; has && i < 4u; i++) {
            uint32_t c = kids_nth(i), len = kids_verse_len(c, s), pg = cur && song.playing ? trk[c].seq_idx / 16u * 16u : 0u;
            const step_t *p = kids_verse_steps(c, s);
            int on = !((stop >> c) & 1u) && !trk[c].p[P_MUTE];
            int32_t y = 31 + (int32_t)i * 19;
            uint16_t rc = on ? KR_COL[kd_role(c)] : T_MID;
            if (pg >= len)
                pg = 0;
            kd_art(5, y, KA_TRK_S_PX, KA_TRK_S[kd_role(c)], rc, bg);
            for (j = 0; j < 16u && pg + j < len; j++) {
                int now = cur && song.playing && trk[c].seq_idx == pg + j;
                cv_rect(28 + (int32_t)j * 5, y + 5, 4, 8, now ? T_TEXT : step_on(&p[pg + j]) ? rc : T_RAISE);
            }
        }
        if (!has) {
            cv_text_in(0, 48, KW_W, &AF_S, "PRESS HERE", T_TEXT, bg);
            cv_text_in(0, 64, KW_W, &AF_S, "TO MAKE IT", T_TEXT, bg);
        }
        cv_text_in(0, 111, KW_W, &AF_S, wait ? "COMING UP" : !has ? "EMPTY" : cur ? (song.playing ? "PLAYING" : "READY") : "JUMP HERE",
                   cur || wait ? T_TEXT : T_MID, bg);
        kd_end(4u + s * (KW_W + 4u), KP_Y);
    }
    if (kw_new(4, 1u + kv.cur + kv.want * 2u + kv.on * 4u)) {
        uint16_t col[4];
        for (i = 0; i < 4u; i++)
            col[i] = i / 2u == kv.cur || i / 2u == kv.want ? KV_COL[i / 2u] : T_RAISE;
        kw_keys(col, 4);
    }
    kw_foot(H, kv.on ? 3 : 2);
}
/* OCT+ there: the other part like this one? */
static void kw_same_draw(void)
{
    static const khint_t S[2] = {{KC_OCTUP, "YES, COPY IT"}, {KC_OCTDN, "NO, GO BACK"}};
    uint32_t to = !kv.cur, j;
    uint16_t bg;
    char q[24];
    if (!ui.force)
        return;
    kd_begin(KB_RW, KO_CARD_H);
    bg = ux_mix(T_BG, K_RED, 22);
    cv_rrect(0, 0, KB_RW, KO_CARD_H, 8, K_RED, T_BG);
    cv_rrect(2, 2, KB_RW - 4, KO_CARD_H - 4, 6, bg, K_RED);
    str_cpy(q, "COPY THE ", sizeof q);
    str_cpy(q + 9, KV_NAME[kv.cur], sizeof q - 9);
    str_cpy(q + str_len(q), "?", 2);
    cv_text_in(0, 12, KB_RW, &AF_M, q, T_TEXT, bg);
    str_cpy(q, "THE OLD ", sizeof q);
    str_cpy(q + 8, KV_NAME[to], sizeof q - 8);
    cv_text_in(0, 38, KB_RW, &AF_S, q, T_TEXT, bg);
    cv_text_in(0, 54, KB_RW, &AF_S, "GOES AWAY", T_TEXT, bg);
    kd_end(4, KO_CARD_Y);
    kd_begin(240, KO_LOW_H);
    for (j = 0; j < 2u; j++)
        cv_key_hint(52, 4 + (int32_t)j * 23, S[j].key, S[j].act, 1, T_BG);
    kd_end(0, KO_LOW_Y);
}
static void kids_set_draw(void)
{
    if (ui.force)
        lcd_fill(0, H_HEAD, 240, 240 - H_HEAD, T_BG);
    kd_head();
    if (kw.ask && kw.open == KW_VERSE)
        kw_same_draw();
    else if (kw.ask)
        kw_ask_draw();
    else if (kw.open <= KW_SONGS)
        kw_songs_draw();
    else if (kw.open == KW_SPEED)
        kw_speed_draw();
    else if (kw.open == KW_NOTES)
        kw_notes_draw();
    else if (kw.open == KW_PARTS || kw.open == KW_NEW)
        kw_parts_draw();
    else if (kw.open == KW_COPY)
        kw_copy_draw();
    else if (kw.open == KW_FILL)
        kw_fill_draw();
    else if (kw.open == KW_VERSE)
        kw_verse_draw();
    else if (kw.open == KW_SILLY)
        kw_silly_draw();
    else
        kw_loud_draw();
}
