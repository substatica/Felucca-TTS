/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca-TTS contributors */
/* Felucca-TTS: speech for the screen (FELUCCA_A11Y). The portable parts are firmware/tts (MIT): tts.c speaks text,
 * announce.c decides what to say and when. This file is Felucca's side, four hooks:
 *   - ui_draw.c draw_column: each knob card as it is drawn (its label, value, unit; the knob just turned) -> a11y_card
 *   - ui_input.c ui_input, before the buttons are read: the speech gesture (below), its buttons and knob taken from the
 *     firmware while it is held -> a11y_input
 *   - main.c's loop, after ui_draw: the screen's name, the menu's row, a dialog, NAME, the track and its sound, the
 *     header's message, MASTER, the tempo, the octave, PLAY / REC, and the name of a button that changed nothing
 *     else -> a11y_frame
 *   - audio.c audio_block: the speech into the DAC's mix, after the metronome (not the USB audio, as the click) ->
 *     a11y_mix; no cost while silent.
 * The dictionary says Felucca's abbreviations as words. */

/* ---- the speech gesture: A11Y_GESTURE's buttons held together (for A11Y_GESTURE_MS at least):
 *        let go without a turn   speech off / on ("SPEECH OFF" is the last thing said; "SPEECH ON")
 *        A11Y_RATE_KNOB turned   the speed, A11Y_RATE_STEP % a detent, A11Y_RATE_MIN .. A11Y_RATE_MAX ("SPEED 130")
 *        A11Y_VOL_KNOB turned    the speech's volume relative to MASTER, A11Y_VOL_STEP % a detent, A11Y_VOL_MIN ..
 *                                A11Y_VOL_MAX ("SPEECH VOLUME 80"); MASTER turns the speech as it turns the music
 * While it is held its buttons and that knob are the gesture's only: the firmware sees neither the taps nor the turns.
 * Define these before this file (or edit them here) to move it. Buttons: (1u << B_*), panel.c's labels.
 * Gestures that do not get in the firmware's way (it acts on HOME, SAVE and the page buttons when they are let go, so
 * those can be taken; the others act when pressed or have holds of their own):
 *   HOME + SAVE together      (the default) together they mean nothing to the firmware; each one alone, as ever
 *   ENV + LFO together        two page buttons; LFO alone held is still MOMENTARY
 *   ARP held 1.5 s            (1u << B_ARP), A11Y_GESTURE_MS 1500: ARP tapped still opens its page
 * Not usable: PLAY, OCT- / OCT+ (they act when pressed; both: octave 0, held: UPDATE MODE), FX GLO SCL EDIT REC SEQ
 * (held: their layers), HOME alone held (MENU), SAVE alone held (UNDO). */
#ifndef A11Y_GESTURE
#define A11Y_GESTURE ((1u << B_HOME) | (1u << B_SAVE))
#endif
#ifndef A11Y_GESTURE_MS
#define A11Y_GESTURE_MS 0u
#endif
#ifndef A11Y_RATE_KNOB
#define A11Y_RATE_KNOB EN_SELECT
#endif
#define A11Y_RATE_STEP 10
#define A11Y_RATE_MIN 50
#define A11Y_RATE_MAX 300
#define A11Y_RATE_DEF 125                      /* % of tts.c's pace: a little faster, a screen reader's */
#ifndef A11Y_VOL_KNOB
#define A11Y_VOL_KNOB EN_ALGO
#endif
#define A11Y_VOL_STEP 10
#define A11Y_VOL_MIN 10
#define A11Y_VOL_MAX 150                       /* (above 100: louder than its peaks' -4 dB under the output's ceiling) */
#define A11Y_VOL_DEF 100
#ifndef A11Y_QUIET_MS
#define A11Y_QUIET_MS 400u                     /* after the gesture is let go, its knobs' turns are still taken (and
                                                * dropped) until they have been still this long: a click finishing as
                                                * the buttons come up is no tempo or track change */
#endif

/* ---- saved: speech on / off and its speed kept with the settings, across power-offs (A11Y_SAVE 1, the default; 0:
 * neither is kept, every power-on starts with the speech on at A11Y_RATE_DEF). Where: A11Y_SAVE_BYTE's bits 1..7, by
 * default MENU > ANIM IDLE's byte (ui.c ui_idle: bit 0 is ANIM IDLE's, 1..7 nobody's, and the firmware only ever
 * changes bit 0 of it): bit 1 the speech OFF, bits 2..7 the speed, 0 = A11Y_RATE_DEF, else 50 + 5 (code - 1) %. All 0
 * in every older setting = on, at the default speed. Written as MENU's settings are (ui.c settings_later: when the
 * view is left or after 10 s, never while the transport runs: a flash erase stops the audio) */
#ifndef A11Y_SAVE
#define A11Y_SAVE 1
#endif
#ifndef A11Y_SAVE_BYTE
#define A11Y_SAVE_BYTE (favorites.factory[15][10])
#endif
/* the speech's volume: A11Y_SAVE_BYTE2's bits 0..3, 0 = A11Y_VOL_DEF, else 10 x code %. By default the last byte of
 * ANALOG's favourites row (presets 248..255: favorites.c fav_bit; ANALOG has a few dozen; not kept if it ever has
 * more, a11y_vol_slot), 0 in every older setting = 100 % */
#ifndef A11Y_SAVE_BYTE2
#define A11Y_SAVE_BYTE2 (favorites.factory[0][31])
#define A11Y_SAVE_BYTE2_FREE (ENGINES[0]->npresets <= 248u)
#endif
#ifndef A11Y_SAVE_BYTE2_FREE
#define A11Y_SAVE_BYTE2_FREE 1
#endif
/* ---- the FM-1 Screen Reader (github.com/charlesvestal/fm1-reader): A11Y_READER 1 (the default) sends what is
 * spoken to a reader on the computer too, over USB-MIDI SysEx (its page speaks it with its own voice, or hands it to
 * the computer's screen reader), whether this voice is on or off. Its shared code is firmware/src/announce.c
 * (fm1-base's device/announce.c, MPL-2.0; copied by fm1-reader's tools/sync_announce.sh, not edited here); the words
 * it links to are firmware/words.tsv's, the list this voice says them with. Silent until a reader says HELLO. */
#ifndef A11Y_READER
#define A11Y_READER 1
#endif
#define A11Y_FALLBACK_MS 400u                  /* a button let go that changed nothing spoken: its name after this */

/* ---- at power-on, as the UI first shows (after the splash): the firmware's name, then (A11Y_BOOT_VERSION 1) its
 * version, "v1.8.3-tts" said "VERSION 1 POINT 8 POINT 3 TTS"; then the first screen. A11Y_BOOT_NAME "" and
 * A11Y_BOOT_VERSION 0: nothing. A button pressed meanwhile cuts it short. Not said when the speech was saved OFF */
#ifndef A11Y_BOOT_NAME
#define A11Y_BOOT_NAME "FELUCCA TTS"
#endif
#ifndef A11Y_BOOT_VERSION
#define A11Y_BOOT_VERSION 1
#endif

#define ANN_SLOTS 12u                          /* 0..3 the cards, 4 MENU's row, 5 6 NAME, 7 the track and its sound,
                                                * 8 MASTER, 9 the tempo, 10 the octave, 11 PLAY / REC */
#define ANN_SPEAK(text, flush) a11y_speak(text, flush, a11y_on)
static uint8_t a11y_on = 1;
static void a11y_speak(const char *text, int flush, int voice);
#include "../tts/tts.c"
#include "../tts/announce.c"
#if A11Y_READER
#ifndef ANN_NAME
#define ANN_NAME "Felucca-TTS " FELUCCA_VERSION   /* the reader shows the firmware and its version */
#endif
#include "ann_words.h"                         /* ANN_WORDS_URL: build/gen, from firmware/words.tsv (gen_words.py) */
#include "announce.c"                          /* fm1-base's: ann_frame, ann_tick, ann_say, ann_on, ann_where */
#if FELUCCA_OTA
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), not sent */
{
    if (!usb.config || usb.suspended || SXQ - (so_w - so_r) < (n + 2u) / 3u)
        return -1;
    return ota_wire_send(p, n);
}
#endif
#else
#define ann_on() 0
#define ann_where() 0
#define ann_tick(now) ((void)(now))
#endif

#if FELUCCA_OTA
/* main.c's loop, a SysEx frame editor.c left (not the editor's): a screen reader's is taken here (1), else OTA's */
static int a11y_sysex(void)
{
#if A11Y_READER
    const uint8_t *p;
    uint8_t f[8];
    uint32_t n, i;
    if (!ota_frame_get(&p, &n) || n < 4u || p[0] != ANN_H0 || p[1] != ANN_H1 || p[2] != ANN_H2)
        return 0;
    for (i = 0; i < n && i < sizeof f; i++)    /* (its few bytes: the frame buffer freed before the answer, as
                                                * editor.c does) */
        f[i] = p[i];
    ota_frame_done();
    ann_frame(f, i, fm1_ms);
    return 1;
#else
    return 0;
#endif
}
#endif

static uint8_t a11y_boot;                      /* the boot announcement: 1 to say, 2 being said (the screens wait) */
static char a11y_boot_text[96];
static int32_t a11y_rate = A11Y_RATE_DEF;
static int32_t a11y_vol = A11Y_VOL_DEF;        /* % of the speech's level, after MASTER */
static char a11y_last[256];                    /* the last thing said (the browser demo shows it) */
static uint32_t a11y_count;

/* how the screen's words are said: firmware/words.tsv (the FM-1 Screen Reader's words file, and this voice's),
 * built into build/gen/tts_words.h (tools/gen_words.py, then tools/gen_tts_words.py) */
#include "tts_words.h"

/* "3/7" -> "3 of 7", "/6" -> "of 6" (not a note value the dictionary says: "1/16"; pages: always, "ENV 1/2" is
 * page 1 of 2), "5 MIN" -> "5 minutes" */
static void a11y_text(char *d, const char *s, uint32_t cap, int pages)
{
    uint32_t n = 0, w, nl[3];
    const char *nb[3];
    int prev_num = 0;
    while (*s && n + 1u < cap) {
        const char *e = s;
        uint32_t len;
        while (*e && *e != ' ')
            e++;
        len = (uint32_t)(e - s);
        if (prev_num && len == 3u && s[0] == 'M' && s[1] == 'I' && s[2] == 'N') {
            str_cpy(d + n, "MINUTES", cap - n);
            n = str_len(d);
        } else if (len && *s == '-' && (len == 1u || (len == 2u && s[1] == '-'))) {
            str_cpy(d + n, "NONE", cap - n);           /* ("--", "-": a value not set; the words list starts at a
                                                        * letter or a digit, as the reader's) */
            n = str_len(d);
        } else if (len == 4u && s[0] == '+' && s[1] == 'O' && s[2] == 'C' && s[3] == 'T') {
            str_cpy(d + n, "PLUS OCT", cap - n);
            n = str_len(d);
        } else if (!pages && (ts_entry(s, &w, nb, nl), w == len)) {
            while (s < e && n + 1u < cap)
                d[n++] = *s++;
        } else {
            const char *p;
            for (p = s; p < e && n + 1u < cap; p++) {
                if (*p == '/' && p + 1 < e && p[1] >= '0' && p[1] <= '9') {
                    str_cpy(d + n, " OF ", cap - n);
                    n = str_len(d);
                } else {
                    d[n++] = *p;
                }
            }
        }
        prev_num = len && s[0] >= '0' && s[0] <= '9';
        s = e;
        while (*s == ' ' && n + 1u < cap)
            d[n++] = *s++;
        d[n] = 0;
    }
    d[n] = 0;
}

/* text said: by this voice (voice: 1; announce.c's own: while the speech is on) and to a listening screen reader
 * (flush: it cuts off what the reader is saying) */
static void a11y_speak(const char *text, int flush, int voice)
{
    if (text[0] && (voice || ann_on())) {     /* ("": a flush only, ann_mute) */
        str_cpy(a11y_last, text, sizeof a11y_last);
        a11y_count++;
    }
    if (voice || !text[0])
        tts_say(text, flush);
#if A11Y_READER
    if (text[0] && ann_on()) {                 /* (the brackets of "[FX] HOLD" out: this voice skips them, and a
                                                * reader would read them out) */
        static char r[ANN_MAX + 1];
        uint32_t n = 0;
        for (; *text && n < ANN_MAX; text++)
            if (*text != '[' && *text != ']')
                r[n++] = *text;
        r[n] = 0;
        ann_say(r, 0, flush ? ANN_NOW : 0u);
    }
#endif
}

/* the screens spoken at all: by this voice, or to a screen reader */
static int a11y_live(void) { return a11y_on || ann_on(); }

static void a11y_init(void)
{
    tts_init();
    tts_dict(TTS_WORDS);
#if A11Y_SAVE
    {   /* the saved state (settings are loaded before: main.c settings_init) */
        uint32_t v = A11Y_SAVE_BYTE, code = v >> 2;
        a11y_on = !((v >> 1) & 1u);
        if (code)
            a11y_rate = 50 + 5 * ((int32_t)code - 1);
        a11y_rate = a11y_rate < A11Y_RATE_MIN ? A11Y_RATE_MIN : a11y_rate > A11Y_RATE_MAX ? A11Y_RATE_MAX : a11y_rate;
        if (A11Y_SAVE_BYTE2_FREE && (A11Y_SAVE_BYTE2 & 15u))
            a11y_vol = 10 * (int32_t)(A11Y_SAVE_BYTE2 & 15u);
        a11y_vol = a11y_vol < A11Y_VOL_MIN ? A11Y_VOL_MIN : a11y_vol > A11Y_VOL_MAX ? A11Y_VOL_MAX : a11y_vol;
        ann_mute(!a11y_on);
    }
#endif
    tts_voice((uint32_t)a11y_rate, 110, 256);
    {   /* the boot announcement: the name, the version (its v off, its dots "POINT", a dash a space) */
        char *t = a11y_boot_text, *d;
        const char *v = A11Y_BOOT_VERSION ? FELUCCA_VERSION : "";
        str_cpy(t, A11Y_BOOT_NAME, sizeof a11y_boot_text);
        if (v[0]) {
            if (t[0])
                str_cpy(t + str_len(t), ", ", sizeof a11y_boot_text - str_len(t));
            str_cpy(t + str_len(t), "VERSION ", sizeof a11y_boot_text - str_len(t));
            if (v[0] == 'v' || v[0] == 'V')
                v++;
            for (d = t + str_len(t); *v && d < t + sizeof a11y_boot_text - 8; v++) {
                if (*v == '.') {
                    str_cpy(d, " POINT ", 8);
                    d += 7;
                } else {
                    *d++ = *v == '-' ? ' ' : *v;
                }
            }
            *d = 0;
        }
        a11y_boot = t[0] && a11y_on;           /* (said by the main loop's first frame: a11y_frame) */
    }
}

static void a11y_store(void)                   /* the state into the settings, written later (A11Y_SAVE) */
{
#if A11Y_SAVE
    uint32_t code = a11y_rate == A11Y_RATE_DEF ? 0u : (uint32_t)(a11y_rate - 50) / 5u + 1u;
    uint8_t v = (uint8_t)((A11Y_SAVE_BYTE & 1u) | (uint32_t)!a11y_on << 1 | (code & 63u) << 2);
    if (v != A11Y_SAVE_BYTE) {
        A11Y_SAVE_BYTE = v;
        settings_later();
    }
    if (A11Y_SAVE_BYTE2_FREE) {
        uint8_t w = (uint8_t)((A11Y_SAVE_BYTE2 & ~15u) | (a11y_vol == A11Y_VOL_DEF ? 0u : (uint32_t)a11y_vol / 10u & 15u));
        if (w != A11Y_SAVE_BYTE2) {
            A11Y_SAVE_BYTE2 = w;
            settings_later();
        }
    }
#endif
}

/* speech on / off: off says "SPEECH OFF" and nothing more; on says "SPEECH ON" (say: 0 = silently, the browser's box) */
static void a11y_set(int on, int say)
{
    a11y_on = (uint8_t)(on != 0);
    ann_mute(!a11y_on);
    if (say)
        a11y_speak(a11y_on ? "SPEECH ON" : "SPEECH OFF", 1, 1);
    a11y_store();
}

static uint32_t a11y_down(void)                /* the buttons down, by label (bit B_*) */
{
    uint32_t b, m = 0;
    for (b = 0; b < NB; b++)
        m |= ((fm1_in.buttons >> panel.btn[b]) & 1u) << b;
    return m;
}

/* ui_input.c, every pass (each ms), before it reads the buttons: the speech gesture. Armed once its buttons are all
 * down (for A11Y_GESTURE_MS); then, until they are all let go, their taps and holds are swallowed as the firmware
 * swallows its own (btn_hold's bit 1; a page button's pending release) and A11Y_RATE_KNOB's turns are taken */
static struct { uint32_t t0, quiet; uint8_t armed, turned; } a11y_g;
/* a knob's steps for the gesture: panel_enc's read, past panel_taken (the scan counts detents at 10 kHz, mid-pass: one
 * landing after this read would reach the tempo or the track further down the same pass if panel_enc still gave it) */
static int32_t a11y_enc(uint32_t role)
{
    int32_t s = fm1_enc_take(panel.enc[role]) * panel.dir[role];
    if (s)
        panel_moved = 1;
    return s;
}
static void a11y_input(void)
{
    uint32_t down = a11y_down(), all = (down & A11Y_GESTURE) == A11Y_GESTURE, b;
    int32_t s;
    if (all && !a11y_g.t0)
        a11y_g.t0 = fm1_ms | 1u;
    if (!all && !a11y_g.armed)
        a11y_g.t0 = 0;
    if (all && !a11y_g.armed && fm1_ms - (a11y_g.t0 & ~1u) >= A11Y_GESTURE_MS) {
        a11y_g.armed = 1;
        a11y_g.turned = 0;
    }
    if (!a11y_g.armed) {                               /* just let go: the knobs' last turns are dropped */
        if (a11y_g.quiet && fm1_ms - a11y_g.quiet < A11Y_QUIET_MS) {
            if ((a11y_enc(A11Y_VOL_KNOB) | a11y_enc(A11Y_RATE_KNOB)) != 0)
                a11y_g.quiet = fm1_ms | 1u;
        } else {
            a11y_g.quiet = 0;
            panel_taken = 0;                           /* the knobs are the firmware's again */
        }
        return;
    }
    a11y_g.quiet = fm1_ms | 1u;
    panel_taken = 1u << A11Y_VOL_KNOB | 1u << A11Y_RATE_KNOB;   /* nobody else reads them, this pass or later */
    if ((s = a11y_enc(A11Y_VOL_KNOB)) != 0) {         /* the volume: said at once, at the new volume */
        char t[24] = "SPEECH VOLUME ";
        a11y_vol += s * A11Y_VOL_STEP;
        a11y_vol = a11y_vol < A11Y_VOL_MIN ? A11Y_VOL_MIN : a11y_vol > A11Y_VOL_MAX ? A11Y_VOL_MAX : a11y_vol;
        a11y_store();
        fmt_int(t + 14, a11y_vol);
        a11y_speak(t, 1, 1);
        a11y_g.turned = 1;
    }
    if ((s = a11y_enc(A11Y_RATE_KNOB)) != 0) {         /* the speed: said at once, at the new speed */
        char t[16] = "SPEED ";
        a11y_rate += s * A11Y_RATE_STEP;
        a11y_rate = a11y_rate < A11Y_RATE_MIN ? A11Y_RATE_MIN : a11y_rate > A11Y_RATE_MAX ? A11Y_RATE_MAX : a11y_rate;
        tts_voice((uint32_t)a11y_rate, 0, 256);
        a11y_store();
        fmt_int(t + 6, a11y_rate);
        a11y_speak(t, 1, 1);
        a11y_g.turned = 1;
    }
    for (b = 0; b < NB; b++)
        if ((A11Y_GESTURE >> b) & 1u) {
            if (b == B_HOME) ui.home_t0 |= 2u;
            if (b == B_SAVE) ui.save_t0 |= 2u;
            if (b == B_REC) ui.rec_t0 |= 2u;
            ui.pg_down &= (uint16_t)~(1u << panel.btn[b]);
        }
    if (!(down & A11Y_GESTURE)) {                      /* all let go: no turn, it was the switch */
        if (!a11y_g.turned)
            a11y_set(!a11y_on, 1);
        a11y_g.armed = 0;
        a11y_g.t0 = 0;
    }
}

/* ui_draw.c draw_column: knob card c (0..3) as it is drawn; hot: its knob was just turned */
static void a11y_card(uint32_t c, const char *label, const char *val, const char *unit, int hot)
{
    char v[28], u[24], l[16];
    if (!a11y_live() || c > 3u)
        return;
    a11y_text(v, val, sizeof v, 0);
    a11y_text(u, str_eq(unit, label) ? "" : unit, sizeof u, 0);
    str_cpy(l, label, sizeof l);
    if (str_eq(label, "LEVEL") && (ui.layer == LAYER_GLO || (ui.home && home_levels()))) {
        /* T1..T4 LEVEL (the GLO layer, HOME's LEVELS): four cards alike but for the track's icon; muted: dim */
        str_cpy(l, "T1 LEVEL", sizeof l);
        l[1] = (char)('1' + c);
        if (trk[c].p[P_MUTE])
            str_cpy(u + str_len(u), ", MUTED", sizeof u - str_len(u));
    }
    if (str_eq(label, "DST") && cur_page()->graph == GR_MOD)
        str_cpy(l, "DEST", sizeof l);          /* (DST: FX's distortion; the MOD page's DST is its destination) */
    ann_item(c, l, v, u, ANN_CARD | (hot ? ANN_TOUCHED : 0));
}

/* the screen's name, what else it says, then announce.c */
static void a11y_frame(void)
{
    char s[48], b[40];
    int live;
    ann_tick(fm1_ms);                          /* (a screen reader not heard for 5 s: gone) */
    live = a11y_live();
    if (an_st.mute == (uint8_t)live)           /* announce.c quiet while neither this voice nor a reader listens */
        ann_mute(!live);
    if (!live)
        return;
    if (ann_where())                           /* a reader asks for the whole screen (and a new one gets it) */
        ann_repeat();
    s[0] = 0;
    if (ui.uboot) {
        str_cpy(s, "UPDATE MODE", sizeof s);
    } else if (ui.menu == 1) {                 /* MENU: the tab, and its row (ANN_FOCUS: spoken as it moves) */
        uint32_t row = ui.menu_sel % MI_COUNT;
        const char *v = "";
        str_cpy(s, "MENU, ", sizeof s);
        str_cpy(s + str_len(s), MTAB_NAME[menu_tab() % MTAB_COUNT], sizeof s - str_len(s));
        if (row == MI_LCLEAR) {
            b[0] = 0;
            if (ml_count()) {
                fmt_int(b, (int32_t)ml_count());
                str_cpy(b + str_len(b), " CC", 8);
            } else {
                str_cpy(b, "NONE", sizeof b);
            }
            v = b;
        } else if (menu_valued(row)) {
            v = menu_vname(row, menu_get(row));
        }
        ann_item(4, MI_NAME[row], v, row == MI_TUNE ? "CT" : "", ANN_FOCUS);   /* (HOLD's value has its "s") */
    } else if (ui.menu == 2) {
        str_cpy(s, "ABOUT", sizeof s);
    } else if (ui.menu == 3) {
        str_cpy(s, "INFO", sizeof s);
    } else if (seq_counting() && !ui.confirm && !name_on()) {
        str_cpy(s, "COUNT IN", sizeof s);
    } else if (ui.confirm) {                   /* the dialog: its question and detail, OCT+ YES, OCT- NO */
        char a[24], d[24];
        confirm_text(a, d);
        str_cpy(s, a, sizeof s);
        if (d[0]) {
            str_cpy(s + str_len(s), ". ", sizeof s - str_len(s));
            str_cpy(s + str_len(s), d, sizeof s - str_len(s));
        }
    } else if (name_on()) {                    /* NAME: the name, and the character at the cursor */
        static const char PUNCT[] = " -._/#+";
        static const char *const PNAME[] = {"SPACE", "DASH", "DOT", "UNDERSCORE", "SLASH", "HASH", "PLUS"};
        uint32_t k;
        str_cpy(s, "NAME", sizeof s);
        ann_item(5, "NAME", nm.s[0] ? nm.s : "EMPTY", "", ANN_CARD);
        if (nm.cur >= nm.len) {
            str_cpy(b, "END", sizeof b);
        } else {
            b[0] = nm.s[nm.cur];
            b[1] = 0;
            for (k = 0; PUNCT[k]; k++)
                if (PUNCT[k] == b[0])
                    str_cpy(b, PNAME[k], sizeof b);
        }
        ann_item(6, "", b, "", ANN_ANY);
    } else if (ui.layer) {
        str_cpy(s, layer_head(), sizeof s);    /* "[FX] HOLD": the brackets are not read */
    } else if (ui.home) {
        str_cpy(s, "HOME", sizeof s);
    } else {
        char ti[20];
        page_title(ti);
        a11y_text(s, ti, sizeof s, 1);
    }
    ann_screen(s);
    if (!ui.menu && !ui.uboot) {               /* the track and its sound: when either changes */
        char pn[20];
        const track_t *t = TSEL;
        str_cpy(b, "T1, ", sizeof b);
        b[1] = (char)('1' + song.sel % NTRK);
        str_cpy(b + str_len(b), ENGINES[t->eng_req % NENGINES]->name, sizeof b - str_len(b));
        sound_name(t, pn);
        if (pn[0]) {
            str_cpy(b + str_len(b), ", ", sizeof b - str_len(b));
            str_cpy(b + str_len(b), pn, sizeof b - str_len(b));
        }
        ann_item(7, "", b, "", ANN_ANY);
    }
    {   /* MASTER, 0..100 % (2 % of hysteresis: the pot's noise is not spoken) */
        static int32_t vol = -1;
        int32_t v = master_knob / 16 * 100 / 1023;
        if (vol < 0 || v - vol >= 2 || vol - v >= 2 || ((v == 0 || v == 100) && v != vol))
            vol = v;
        fmt_int(b, vol);
        ann_item(8, "VOLUME", b, "%", ANN_ANY);
    }
    fmt_int(b, song.g[G_BPM]);                 /* the tempo: spoken when SELECT (or GLO + SELECT) turns it, not when
                                                * a MIDI clock moves it */
    ann_item(9, "BPM", b, "", ui.bpm_t ? ANN_TOUCHED : 0);
    b[0] = 0;                                  /* the octave */
    if (song.octave > 0)
        str_cpy(b, "+", sizeof b);
    fmt_int(b + str_len(b), song.octave);
    ann_item(10, "OCTAVE", b, "", ANN_ANY);
    str_cpy(b, song.playing ? "PLAYING" : "STOPPED", sizeof b);   /* PLAY, REC */
    if ((song.rec >> song.sel) & 1u)
        str_cpy(b + str_len(b), ((step_record_mask >> song.sel) & 1u) ? ", STEP RECORD" : ", RECORD", sizeof b - str_len(b));
    ann_item(11, "", b, "", ANN_ANY);
    ann_notice(ui.msg_t ? ui.msg : "");
    {   /* the boot announcement, from the main loop's first frame (the audio surely running, the boot's flash work and
         * waits over), then the first screen once it is said; a button pressed (a new press, not one read down since
         * power-on) goes on at once */
        static uint32_t boot_btn;
        uint32_t down = a11y_down();
        if (a11y_boot == 1u) {
            a11y_speak(a11y_boot_text, 1, 1);
            a11y_boot = 2;
            boot_btn = down;
        } else if (a11y_boot == 2u && ((down & ~boot_btn) || !tts_busy())) {
            a11y_boot = 0;
        }
        boot_btn = down;
    }
    if (!a11y_boot)
        ann_update(fm1_ms);
    {   /* the FX layer's live effects (perform.c): an effect's name as its key turns it on ("TAPE STOP"), a black key's
         * mute ("MUTE T1"); with FX LATCH also as one goes off ("TAPE STOP OFF": held, letting the key go says it).
         * Said at once, over anything else: a performance does not wait */
        static uint32_t was;
        uint32_t on = perf_kill ? 0u : (perf_held | perf_latched), k;
        char t[96];
        t[0] = 0;
        for (k = 0; k < PF_N; k++) {
            uint32_t m = 1u << k;
            const char *n = k < PF_NFX ? PF_NAME[k] : 0;
            char mu[8] = "MUTE T1";
            if (k >= PF_M1) {
                mu[6] = (char)('1' + k - PF_M1);
                n = mu;
            }
            if (((on & m) && !(was & m)) || (perf_latch_on && !(on & m) && (was & m))) {
                if (t[0])
                    str_cpy(t + str_len(t), ", ", sizeof t - str_len(t));
                str_cpy(t + str_len(t), n, sizeof t - str_len(t));
                if (!(on & m))
                    str_cpy(t + str_len(t), " OFF", sizeof t - str_len(t));
            }
        }
        if (t[0])
            a11y_speak(t, 1, a11y_on);
        was = on;
    }
    {   /* the tracks' mutes (GLO's black keys, C4 all on, MIDI ..; not when a knob just turned one: MIXER's MUTE card
         * says it), GLO's solo keys as they are pressed, FILL as it starts */
        static uint32_t mutes = 0xFFu, solo, fill;
        uint32_t m = 0, k, ch;
        char t[64];
        t[0] = 0;
        for (k = 0; k < NTRK; k++)
            m |= (uint32_t)(trk[k].p[P_MUTE] != 0) << k;
        ch = mutes == 0xFFu || ui.hot_t ? 0u : m ^ mutes;
        if (ch && !m && (ch & (ch - 1u))) {
            str_cpy(t, "ALL TRACKS UNMUTED", sizeof t);
        } else {
            for (k = 0; k < NTRK; k++)
                if ((ch >> k) & 1u) {
                    char n[16] = "T1 ";
                    n[1] = (char)('1' + k);
                    str_cpy(n + 3, (m >> k) & 1u ? "MUTED" : "UNMUTED", sizeof n - 3);
                    if (t[0])
                        str_cpy(t + str_len(t), ", ", sizeof t - str_len(t));
                    str_cpy(t + str_len(t), n, sizeof t - str_len(t));
                }
        }
        mutes = m;
        for (k = 0; k < NTRK; k++)
            if ((perf_solo >> k) & 1u & ~(solo >> k)) {
                char n[12] = "SOLO T1";
                n[6] = (char)('1' + k);
                if (t[0])
                    str_cpy(t + str_len(t), ", ", sizeof t - str_len(t));
                str_cpy(t + str_len(t), n, sizeof t - str_len(t));
            }
        solo = perf_solo;
        if (seq_fill && !fill)
            str_cpy(t + str_len(t), t[0] ? ", FILL" : "FILL", sizeof t - str_len(t));
        fill = seq_fill;
        if (t[0])
            a11y_speak(t, 1, a11y_on);
    }
    {   /* a button whose press said nothing (HOME on HOME, OCT+ at +3, a page button on its page ..): its name, once it
         * is let go and nothing else was said */
        static uint32_t prev, said, t;
        static uint8_t btn, pend, up;
        uint32_t down = a11y_down(), now = down & ~prev, k;
        prev = down;
        if (a11y_g.armed) {
            pend = 0;
        } else if (now) {
            for (k = 0; k < NB; k++)
                if ((now >> k) & 1u)
                    btn = (uint8_t)k;
            pend = 1;
            up = 0;
            said = a11y_count;
        }
        if (pend && a11y_count != said) {
            pend = 0;
        } else if (pend && !((down >> btn) & 1u)) {
            if (!up) {
                up = 1;
                t = fm1_ms;
            } else if (fm1_ms - t >= A11Y_FALLBACK_MS) {
                pend = 0;
                a11y_speak(B_NAME[btn], 1, a11y_on);
            }
        }
    }
}

/* audio.c audio_block: the speech into the DAC's mix (Q15 stereo, n <= CTL frames), turned by MASTER as the music and
 * the click are, and by the speech's own volume (the gesture); at MASTER full and 100 % its peaks about -4 dB under
 * the output's ceiling (audio.c OUT_SHIFT) */
static __attribute__((noinline)) void a11y_mix(int32_t *out, uint32_t n)
{
    int16_t b[CTL];
    uint32_t i;
    int32_t g;
    if (n > CTL)
        n = CTL;
    if (!tts_render_at(b, n, FS))
        return;
    g = (int32_t)(song.master_q12 * (uint32_t)a11y_vol / 100u);   /* MASTER (Q12, as click.c) x the speech's volume */
    for (i = 0; i < n; i++) {
        int32_t s = b[i] * g >> 12, l = out[2u * i] + s, r = out[2u * i + 1u] + s;
        out[2u * i] = l > 32767 ? 32767 : l < -32767 ? -32767 : l;
        out[2u * i + 1u] = r > 32767 ? 32767 : r < -32767 ? -32767 : r;
    }
}
