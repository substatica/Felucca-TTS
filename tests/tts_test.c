/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Felucca-TTS contributors */
/* firmware/tts on the host: the letter-to-sound rules on known words, the synthesiser's level, timing and silence,
 * and WAV files to listen to.
 *   cc -O2 -Ifirmware/tts tests/tts_test.c -o build/tts_test && build/tts_test [out_dir]
 *   (or emcc -O2 -sNODERAWFS ... and node) */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../firmware/tts/tts.c"

static int fails;
static const char *ph(const char *text, char *out)     /* text -> phonemes, as tts_say makes them */
{
    ts_buf_t b;
    b.n = 0;
    ts_expand(text);
    ts_text(&b, ts_x);
    while (b.n && b.p[b.n - 1u] == ' ')
        b.n--;
    memcpy(out, b.p, b.n);
    out[b.n] = 0;
    return out;
}
static void expect_ph(const char *text, const char *want)
{
    char g[TS_MAXPH + 1];
    if (strcmp(ph(text, g), want)) {
        printf("FAIL phonemes %-12s got '%s' want '%s'\n", text, g, want);
        fails++;
    }
}
/* the words list, read as the FM-1 Screen Reader reads a words file: text said as plain is (same 0: is not) */
static void expect_said(const char *text, const char *plain, int same)
{
    char g[TS_MAXPH + 1], w[TS_MAXPH + 1];
    const char *const *d = ts_dict_p;
    ph(text, g);
    ts_dict_p = 0;
    ph(plain, w);
    ts_dict_p = d;
    if ((strcmp(g, w) == 0) != same) {
        printf("FAIL words %-16s '%s' %s '%s' ('%s')\n", text, g, same ? "!=" : "==", w, plain);
        fails++;
    }
}

static void wav(const char *path, const int16_t *s, uint32_t n, uint32_t rate)
{
    FILE *f = fopen(path, "wb");
    uint32_t v;
    if (!f)
        return;
    fwrite("RIFF", 1, 4, f); v = 36 + n * 2; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    v = 1 | 1 << 16; fwrite(&v, 4, 1, f); fwrite(&rate, 4, 1, f); v = rate * 2; fwrite(&v, 4, 1, f);
    v = 2 | 16 << 16; fwrite(&v, 4, 1, f);
    fwrite("data", 1, 4, f); v = n * 2; fwrite(&v, 4, 1, f);
    fwrite(s, 2, n, f);
    fclose(f);
}

static int16_t buf[TTS_RATE * 20];
/* speak, render until silent: the samples (at rate), peak and RMS */
static uint32_t say(const char *text, uint32_t rate, int32_t *peak, double *rms)
{
    uint32_t n = 0, quiet = 0;
    double e = 0;
    *peak = 0;
    tts_say(text, 1);
    while (n + 64u < sizeof buf / 2u && quiet < 2u) {
        uint32_t k = rate == TTS_RATE ? tts_render(buf + n, 64) : tts_render_at(buf + n, 64, rate), i;
        quiet = k ? 0u : quiet + 1u;
        for (i = 0; i < 64u; i++) {
            int32_t a = abs(buf[n + i]);
            if (a > *peak) *peak = a;
            e += (double)buf[n + i] * buf[n + i];
        }
        n += 64u;
    }
    *rms = n ? __builtin_sqrt(e / n) : 0;
    return n;
}

int main(int argc, char **argv)
{
    static const char *const DICT[] = {"ATK", "attack", "1/16", "sixteenth", "LFO", "L F O", "T#", "track #",
                                       "MIDI CH #", "MIDI channel #", "MIDI", "middy", "NEW LINE *", "new line",
                                       "LEN # TO #", "length # to #", "OCT+", "octave up", "OCT", "octave", 0};
    static const char *const SAY[] = {"Home", "Attack 64", "Envelope 2 of 2. Cutoff, 1 2 7.", "Felucca speaks",
                                      "decay release sustain resonance", "minus 12 plus 0.4 percent 50%",
                                      "LFO rate 1/16", "Track 2, FM6, Glass Bells", "the quick brown fox jumps over the lazy dog",
                                      "S SH F TH", "ATK", 0};
    const char *dir = argc > 1 ? argv[1] : ".";
    char path[512];
    uint32_t i;
    tts_init();
    tts_dict(DICT);
    /* letter to sound (the NRL rules' own results, in tts.c's characters) */
    expect_ph("cat", "kat");
    expect_ph("the", "D@");
    expect_ph("speech", "spiC");
    expect_ph("phone", "fon");
    expect_ph("night", "nYt");
    expect_ph("ship", "SIp");
    expect_ph("LFO", "El Ef o");                  /* the dictionary: L F O, spelled */
    expect_ph("ATK", "atak");                     /* the dictionary: attack (TT, CK: one T, one K) */
    expect_ph("12", "twElv");
    expect_ph("127", "w^n h^ndr@d twEnti sEv@n");
    expect_ph("-3", "mYn@s Tri");
    expect_ph("0.4", "zIro pynt fOr");
    expect_ph("1/16", "sIkstinT");
    expect_ph("BPM", "bi pi Em");
    expect_ph("a, b.", "e,bi.");
    /* the words list (an FM-1 Screen Reader words file's rules) */
    expect_said("atk", "attack", 1);                          /* capitals or not */
    expect_said("ATK2", "attack 2", 0);                       /* whole words only */
    expect_said("T2 LEVEL", "track 2 level", 1);              /* "#": a number, said */
    expect_said("T-1", "track -1", 1);                        /* (with its sign) */
    expect_said("T", "track", 0);                             /* "#" needs one */
    expect_said("MIDI CH 3", "MIDI channel 3", 1);            /* the longest match */
    expect_said("MIDI", "middy", 1);
    expect_said("NEW LINE FOO", "new line", 1);               /* "*": a word, left out */
    expect_said("LEN 2 TO 9", "length 2 to 9", 1);            /* two numbers, in order */
    expect_said("OCT+ 1", "octave up 1", 1);                  /* a symbol in an entry */
    expect_said("OCT 2", "octave 2", 1);
    expect_said("C#3 F#", "C sharp 3 F sharp", 1);            /* the reader's own: sharps .. */
    expect_said("RATCH x2 x1", "RATCH 2 times 1 time", 1);    /* .. and times */
    expect_said("LFO, ATK.", "L F O, attack.", 1);            /* punctuation kept */
    /* the synthesiser: sound, a sane level, silence after */
    for (i = 0; SAY[i]; i++) {
        int32_t pk;
        double rms;
        uint32_t n = say(SAY[i], TTS_RATE, &pk, &rms);
        printf("%-44s %5.2f s  peak %5d  rms %6.0f\n", SAY[i], n / (double)TTS_RATE, pk, rms);
        if (pk < 2000 || pk >= 32767 || n < TTS_RATE / 10u) {
            printf("FAIL level / length\n");
            fails++;
        }
        snprintf(path, sizeof path, "%s/tts_%u.wav", dir, i);
        wav(path, buf, n, TTS_RATE);
    }
    {   /* at 44.1 kHz, as Felucca mixes it */
        int32_t pk;
        double rms;
        uint32_t n = say("Felucca at forty four point one kilohertz", 44100, &pk, &rms);
        snprintf(path, sizeof path, "%s/tts_44k.wav", dir);
        wav(path, buf, n, 44100);
        printf("44.1 kHz: %.2f s peak %d\n", n / 44100.0, pk);
    }
    {   /* a flush mid-word: the new speech, at once */
        int16_t b[256];
        tts_say("this is a long sentence that will be cut short", 1);
        tts_render(b, 256);
        tts_say("stop", 1);
        tts_render(b, 256);
        if (ts_qr != ts_flush_to + 1u && ts_qr < ts_flush_to) {
            printf("FAIL flush\n");
            fails++;
        }
    }
    {   /* silent: no cost, zeros */
        int16_t b[64];
        int32_t pk;
        double rms;
        say("x", TTS_RATE, &pk, &rms);
        if (tts_render(b, 64) || b[0] || tts_busy()) {
            printf("FAIL silence\n");
            fails++;
        }
    }
    printf(fails ? "tts: %d FAILED\n" : "tts: ok\n", fails);
    return fails != 0;
}
