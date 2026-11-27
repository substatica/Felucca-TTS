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
static void expect_ph(const char *text, const char *want)
{
    ts_buf_t b;
    b.n = 0;
    ts_text(&b, text, 0);
    while (b.n && b.p[b.n - 1u] == ' ')
        b.n--;
    b.p[b.n] = 0;
    if (strcmp(b.p, want)) {
        printf("FAIL phonemes %-12s got '%s' want '%s'\n", text, b.p, want);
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
    static const char *const DICT[] = {"ATK", "attack", "1/16", "sixteenth", "LFO", "L F O", 0};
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
