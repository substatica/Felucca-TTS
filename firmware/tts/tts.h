/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Felucca-TTS contributors */
/* tts: a very small text-to-speech for firmware. English text -> phonemes (the NRL letter-to-sound rules, a word
 * dictionary the firmware gives) -> a formant synthesiser (four cascade resonators, a noise branch), integer maths
 * only, no allocation, no libc, about 10 KB of code and tables and 1 KB of RAM.
 *
 * Two sides, one producer and one consumer:
 *   - the main loop: tts_say() turns text into phonemes with their timing and pitch, onto a queue;
 *   - the audio side (an interrupt is fine): tts_render() / tts_render_at() take the queue and make 16-bit mono
 *     samples. While nothing is queued they return 0 at once, the buffer zeroed: no cost when silent.
 * Porting: compile tts.c (it includes tts_rules.h), call tts_init() once, tts_say() from the UI, mix
 * tts_render_at(buf, n, your_rate) into your output. TTS_BARRIER orders the queue's stores for the consumer (the
 * default is a compiler barrier: enough on one core; define it as a memory barrier where the two sides run on two
 * cores). */
#ifndef TTS_H
#define TTS_H
#include <stdint.h>

#define TTS_RATE 22050u          /* the synthesiser's own sample rate (tts_render_at resamples to yours) */
#ifndef TTS_QN
#define TTS_QN 256u              /* queued phoneme segments (3 bytes each): about 8 s of speech */
#endif

void tts_init(void);
/* words said otherwise: {"WORD", "replacement text", ..., 0}, the WORD in capitals; matched on a whole token first
 * ("1/16", "OCT+") then on each run of letters ("ATK"). The replacement is read as text (and looked up once more) */
void tts_dict(const char *const *pairs);
/* rate: 100 normal, 200 twice as fast (50..300); pitch: Hz (60..200, 0 keeps it); volume 0..256 */
void tts_voice(uint32_t rate, uint32_t pitch, uint32_t volume);
/* speak text (main loop). flush: drop what is still queued or sounding first. 0: it did not all fit */
int tts_say(const char *text, int flush);
void tts_stop(void);
int tts_busy(void);              /* something is queued or still sounding */
/* n samples at TTS_RATE / at `rate` Hz into out (audio side); the number of sounding samples, 0 = silence */
uint32_t tts_render(int16_t *out, uint32_t n);
uint32_t tts_render_at(int16_t *out, uint32_t n, uint32_t rate);
#endif
