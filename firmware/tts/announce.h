/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Felucca-TTS contributors */
/* announce: what a screen reader of a small instrument says, and when; any firmware, any speech (ANN_SPEAK, by
 * default tts_say). Each UI frame the firmware tells what is on the screen, then calls ann_update:
 *
 *     ann_screen("ENV 1");                                    the screen's name (page, menu, dialog, ..)
 *     ann_item(0, "ATK", "12", "ms", ANN_CARD | touched);     what each control shows (slot 0..ANN_SLOTS-1)
 *     ann_notice(msg);                                        a transient message, "" when none
 *     ann_update(now_ms);
 *
 * It speaks: a new screen (once it has stayed ANN_SCREEN_MS), with its cards' names and values (ann_verbose);
 * the value of a control the user turns (ANN_TOUCHED), its name first when it is another control than the last one
 * spoken, at most every ANN_VALUE_MAX_MS while it keeps turning and once more when it rests; the selected row of a
 * list (ANN_FOCUS) as it moves; anything marked ANN_ANY when it changes (the track, the sound); notices. Newer speech
 * cuts older speech off. Nothing is allocated; the texts are copied (truncated to their buffers). */
#ifndef ANNOUNCE_H
#define ANNOUNCE_H
#include <stdint.h>

#ifndef ANN_SLOTS
#define ANN_SLOTS 8u              /* controls tracked (a firmware may want more: define it first) */
#endif
enum {
    ANN_CARD = 1,        /* a control of the screen: read with the screen's name */
    ANN_TOUCHED = 2,     /* the user is changing it (this frame): speak its value as it changes */
    ANN_FOCUS = 4,       /* the selected item of a list: speak it when it becomes another or changes */
    ANN_ANY = 8,         /* speak any change of it */
};
#define ANN_SCREEN_MS 120u       /* a screen is spoken once it has stayed this long (no chatter while paging fast) */
#define ANN_VALUE_MS 120u        /* a value is spoken once it rests this long .. */
#define ANN_VALUE_MAX_MS 450u    /* .. or every this long while it keeps changing */

extern uint8_t ann_verbose;      /* 1 (default): a new screen's cards are read after its name */
void ann_screen(const char *name);
void ann_item(uint32_t slot, const char *label, const char *value, const char *unit, uint32_t flags);
void ann_notice(const char *text);
void ann_update(uint32_t now_ms);
void ann_repeat(void);           /* say the screen and its cards again (a "where am I" button) */
void ann_mute(int on);           /* stop speaking (and stay quiet) / speak again */
#endif
