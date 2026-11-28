/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Felucca-TTS contributors */
/* announce: a screen reader's timing and wording (announce.h). Internals are an_ (a unity build includes this). */
#include "announce.h"
#ifndef ANN_SPEAK
#include "tts.h"
#define ANN_SPEAK(text, flush) tts_say(text, flush)
#endif

typedef struct {
    char label[16], value[28];
    uint8_t flags;
    uint8_t here, here_now;       /* shown last frame / this frame */
    uint8_t pend, named;          /* to speak; with its name */
    uint32_t t_first, t_last;     /* its first and latest change not spoken yet */
} an_item_t;
static struct {
    char scr[48], scr_seen[48];
    uint8_t scr_pend, repeat, mute;
    uint32_t scr_t, now;
    char note[40];
    uint8_t note_pend;
    an_item_t it[ANN_SLOTS];
    int32_t last_slot;
    char last_label[16];
    char out[256];
} an_st = {.last_slot = -1};
uint8_t ann_verbose = 1;

static void an_cpy(char *d, const char *s, uint32_t n)
{
    uint32_t i = 0;
    while (s && s[i] && i + 1u < n) {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static int an_eq(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
static void an_add(const char *s)
{
    uint32_t n = 0;
    while (an_st.out[n])
        n++;
    an_cpy(an_st.out + n, s, sizeof an_st.out - n);
}
static void an_say_item(const an_item_t *it, int named)
{
    if (an_st.out[0])
        an_add(", ");
    if (named && it->label[0]) {
        an_add(it->label);
        an_add(" ");
    }
    an_add(it->value);
}

void ann_screen(const char *name) { an_cpy(an_st.scr, name, sizeof an_st.scr); }
void ann_item(uint32_t slot, const char *label, const char *value, const char *unit, uint32_t flags)
{
    an_item_t *it;
    char v[sizeof it->value];
    if (slot >= ANN_SLOTS)
        return;
    it = &an_st.it[slot];
    an_cpy(v, value, sizeof v);
    if (unit && unit[0]) {
        uint32_t n = 0;
        while (v[n])
            n++;
        an_cpy(v + n, " ", sizeof v - n);
        an_cpy(v + n + 1u, unit, sizeof v - n - 1u);
    }
    it->here_now = 1;
    if (!it->here || !an_eq(it->label, label ? label : "")) {   /* new here, or another control in its place */
        an_cpy(it->label, label, sizeof it->label);
        an_cpy(it->value, v, sizeof it->value);
        it->pend = (flags & ANN_FOCUS) && it->here;             /* a list's selection moved: say it, named */
        it->named = 1;
        it->t_first = it->t_last = an_st.now;
    } else if (!an_eq(it->value, v)) {
        an_cpy(it->value, v, sizeof it->value);
        if (flags & (ANN_TOUCHED | ANN_ANY | ANN_FOCUS)) {
            if (!it->pend)
                it->t_first = an_st.now;
            it->pend = 1;
            it->t_last = an_st.now;
        }
    }
    it->flags = (uint8_t)flags;
}
void ann_notice(const char *text)
{
    if (!text || !text[0]) {
        an_st.note[0] = 0;
        return;
    }
    if (!an_eq(text, an_st.note)) {
        an_cpy(an_st.note, text, sizeof an_st.note);
        an_st.note_pend = 1;
    }
}
void ann_repeat(void) { an_st.repeat = 1; }
void ann_mute(int on)
{
    an_st.mute = (uint8_t)(on != 0);
    if (on)
        ANN_SPEAK("", 1);
}

void ann_update(uint32_t now)
{
    uint32_t k;
    an_st.now = now;
    for (k = 0; k < ANN_SLOTS; k++) {
        an_item_t *it = &an_st.it[k];
        it->here = it->here_now;
        it->here_now = 0;
        if (!it->here)
            it->pend = 0;
    }
    if (!an_eq(an_st.scr, an_st.scr_seen)) {
        an_cpy(an_st.scr_seen, an_st.scr, sizeof an_st.scr_seen);
        an_st.scr_pend = 1;
        an_st.scr_t = now;
    }
    if (an_st.mute) {
        an_st.scr_pend = an_st.note_pend = an_st.repeat = 0;
        return;
    }
    an_st.out[0] = 0;
    if ((an_st.scr_pend && now - an_st.scr_t >= ANN_SCREEN_MS) || an_st.repeat) {   /* the screen, its cards, its row */
        an_add(an_st.scr_seen);
        for (k = 0; k < ANN_SLOTS; k++) {
            an_item_t *it = &an_st.it[k];
            if (it->here && (((it->flags & ANN_CARD) && (ann_verbose || an_st.repeat) && it->label[0]) ||
                             (it->flags & ANN_FOCUS)))
                an_say_item(it, 1);
            it->pend = 0;
        }
        an_st.scr_pend = an_st.repeat = 0;
        an_st.last_slot = -1;
    } else if (!an_st.scr_pend) {                         /* values that changed, once they rest (or now and then) */
        for (k = 0; k < ANN_SLOTS; k++) {
            an_item_t *it = &an_st.it[k];
            int named;
            if (!it->pend || (now - it->t_last < ANN_VALUE_MS && now - it->t_first < ANN_VALUE_MAX_MS))
                continue;
            named = it->named || (int32_t)k != an_st.last_slot || !an_eq(it->label, an_st.last_label) || (it->flags & ANN_ANY);
            an_say_item(it, named);
            it->pend = it->named = 0;
            an_st.last_slot = (int32_t)k;
            an_cpy(an_st.last_label, it->label, sizeof an_st.last_label);
        }
    }
    if (an_st.note_pend && !an_st.scr_pend) {
        if (an_st.out[0])
            an_add(". ");
        an_add(an_st.note);
        an_st.note_pend = 0;
    }
    if (an_st.out[0])
        ANN_SPEAK(an_st.out, 1);
}
