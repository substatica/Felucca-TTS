/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Felucca-TTS contributors */
/* tts: text -> phonemes -> a formant synthesiser (tts.h). Internals are ts_ / TS_ (a unity build includes this file
 * among others: no name of it clashes). */
#include "tts.h"
#include "tts_rules.h"

#ifndef TTS_BARRIER
#define TTS_BARRIER() __asm__ volatile("" ::: "memory")
#endif
#define TS_FRAME (TTS_RATE / 100u)   /* a frame: 10 ms, the parameters' step */
#define TS_MAXPH 200u                /* phonemes of one tts_say */
#ifndef TS_XN
#define TS_XN 400u                   /* one tts_say's text, the words list's words put in */
#endif

/* ------------------------------------------------------------ phonemes --- */
/* The rules' phonemes (tools/gen_tts_rules.py PH), then the pauses and the segments the stops, affricates and
 * diphthongs go on with (nx): 1..3 P T K's release, 4..6 B D G's, 7 aspiration, 8 9 CH JH's frication, x X the glide
 * to IY / UW */
static const char TS_PH[] = " ,.iIeEaAOoUuR@^YWypbtdkgfvTDszSZhmnNlwjrCJ123456789xX";
enum { TS_V = 1, TS_NEXT = 2, TS_SLOW = 4, TS_KEEP = 8 };   /* vowel; formants of the next one; slow glide; none */
typedef struct {
    uint8_t f1, f2, f3;          /* formants: Hz / 10, F3 (Hz / 10) - 100 */
    uint8_t dur;                 /* frames (10 ms) at rate 100 */
    uint8_t av, an;              /* voicing, noise 0..63 */
    uint8_t nf;                  /* noise: 0 through the formants (aspiration), 1..60 a band at nf * 100 Hz, 255 flat */
    uint8_t fl;                  /* TS_V TS_NEXT TS_SLOW TS_KEEP */
    char nx;                     /* the segment that follows, 0 = none */
} ts_ph_t;
static const ts_ph_t TS_TAB[] = {
    {0, 0, 0, 1, 0, 0, 0, TS_KEEP, 0},              /* ' ' between words */
    {0, 0, 0, 14, 0, 0, 0, TS_KEEP, 0},             /* ,   */
    {0, 0, 0, 28, 0, 0, 0, TS_KEEP, 0},             /* .   */
    {28, 225, 190, 11, 63, 0, 0, TS_V, 0},          /* i IY */
    {40, 192, 156, 8, 63, 0, 0, TS_V, 0},           /* I IH */
    {48, 200, 160, 8, 63, 0, 0, TS_V, 'x'},         /* e EY */
    {55, 177, 149, 9, 63, 0, 0, TS_V, 0},           /* E EH */
    {69, 166, 149, 12, 63, 0, 0, TS_V, 0},          /* a AE */
    {71, 110, 154, 12, 63, 0, 0, TS_V, 0},          /* A AA */
    {59, 88, 154, 12, 63, 0, 0, TS_V, 0},           /* O AO */
    {54, 96, 145, 9, 63, 0, 0, TS_V, 'X'},          /* o OW */
    {45, 103, 138, 8, 63, 0, 0, TS_V, 0},           /* U UH */
    {31, 94, 132, 11, 63, 0, 0, TS_V, 0},           /* u UW */
    {47, 138, 69, 11, 63, 0, 0, TS_V, 0},           /* R ER */
    {50, 140, 140, 5, 60, 0, 0, TS_V, 0},           /* @ AX */
    {64, 123, 155, 8, 63, 0, 0, TS_V, 0},           /* ^ AH */
    {66, 120, 155, 10, 63, 0, 0, TS_V, 'x'},        /* Y AY */
    {68, 115, 145, 10, 63, 0, 0, TS_V, 'X'},        /* W AW */
    {56, 88, 150, 9, 63, 0, 0, TS_V, 'x'},          /* y OY */
    {20, 90, 110, 5, 0, 0, 0, 0, '1'},              /* p */
    {20, 90, 110, 4, 12, 0, 0, 0, '4'},             /* b */
    {20, 170, 160, 5, 0, 0, 0, 0, '2'},             /* t */
    {20, 170, 160, 4, 12, 0, 0, 0, '5'},            /* d */
    {20, 190, 150, 5, 0, 0, 0, 0, '3'},             /* k */
    {20, 190, 150, 4, 12, 0, 0, 0, '6'},            /* g */
    {34, 110, 110, 9, 0, 22, 255, 0, 0},            /* f */
    {22, 110, 110, 6, 30, 14, 255, 0, 0},           /* v */
    {32, 130, 154, 9, 0, 18, 255, 0, 0},            /* T TH */
    {27, 130, 154, 5, 32, 12, 255, 0, 0},           /* D DH */
    {32, 140, 153, 10, 0, 40, 55, 0, 0},            /* s */
    {24, 140, 153, 7, 30, 30, 55, 0, 0},            /* z */
    {30, 184, 175, 10, 0, 40, 26, 0, 0},            /* S SH */
    {30, 184, 175, 7, 30, 30, 26, 0, 0},            /* Z ZH */
    {0, 0, 0, 5, 0, 26, 0, TS_NEXT, 0},             /* h HH */
    {28, 90, 120, 7, 40, 0, 0, 0, 0},               /* m */
    {28, 170, 160, 7, 40, 0, 0, 0, 0},              /* n */
    {28, 230, 175, 7, 40, 0, 0, 0, 0},              /* N NG */
    {36, 105, 160, 6, 50, 0, 0, TS_SLOW, 0},        /* l */
    {29, 61, 115, 5, 50, 0, 0, TS_SLOW, 0},         /* w */
    {26, 207, 202, 5, 50, 0, 0, TS_SLOW, 0},        /* j Y */
    {33, 106, 38, 6, 50, 0, 0, TS_SLOW, 0},         /* r */
    {20, 170, 160, 5, 0, 0, 0, 0, '8'},             /* C CH */
    {20, 170, 160, 4, 12, 0, 0, 0, '9'},            /* J JH */
    {20, 90, 110, 2, 0, 30, 255, 0, '7'},           /* 1 P release */
    {20, 170, 160, 2, 0, 40, 40, 0, '7'},           /* 2 T */
    {20, 190, 150, 2, 0, 40, 20, 0, '7'},           /* 3 K */
    {20, 90, 110, 1, 30, 15, 255, 0, 0},            /* 4 B */
    {20, 170, 160, 1, 30, 25, 40, 0, 0},            /* 5 D */
    {20, 190, 150, 1, 30, 25, 20, 0, 0},            /* 6 G */
    {0, 0, 0, 3, 0, 22, 0, TS_NEXT, 0},             /* 7 aspiration */
    {30, 184, 175, 6, 0, 40, 26, 0, 0},             /* 8 CH's SH */
    {30, 184, 175, 5, 30, 30, 26, 0, 0},            /* 9 JH's ZH */
    {30, 220, 190, 6, 63, 0, 0, TS_V | TS_SLOW, 0}, /* x glide to IY */
    {35, 90, 130, 6, 63, 0, 0, TS_V | TS_SLOW, 0},  /* X glide to UW */
};
_Static_assert(sizeof TS_TAB / sizeof TS_TAB[0] == sizeof TS_PH - 1u, "tts: a row per phoneme");

static uint32_t ts_idx(char c)    /* a phoneme's row, 0 (a word gap) for none */
{
    uint32_t i;
    for (i = 0; TS_PH[i]; i++)
        if (TS_PH[i] == c)
            return i;
    return 0;
}

/* ------------------------------------------------------- the queue --- */
typedef struct { uint8_t ph, dur, f0; } ts_seg_t;     /* f0: Hz / 2 */
static ts_seg_t ts_q[TTS_QN];
static volatile uint32_t ts_qw, ts_qr;                 /* written by the main loop / by the audio side */
static volatile uint32_t ts_flush_to, ts_gen;          /* tts_say(.., 1): the audio side skips to ts_flush_to */
static uint32_t ts_seen;                               /* (the audio side's copy of ts_gen) */
static const char *const *ts_dict_p;
static uint32_t ts_rate = 100, ts_pitch = 110, ts_vol = 256;

/* ------------------------------------------------- the synthesiser --- */
typedef struct { int32_t a, b, c, y1, y2; } ts_res_t;
static const int16_t TS_COS[65] = {   /* cos, a quarter turn in 64 steps, Q14 */
    16384, 16379, 16364, 16340, 16305, 16261, 16207, 16143, 16069, 15986, 15893, 15791, 15679, 15557, 15426, 15286,
    15137, 14978, 14811, 14635, 14449, 14256, 14053, 13842, 13623, 13395, 13160, 12916, 12665, 12406, 12140, 11866,
    11585, 11297, 11003, 10702, 10394, 10080, 9760, 9434, 9102, 8765, 8423, 8076, 7723, 7366, 7005, 6639, 6270, 5897,
    5520, 5139, 4756, 4370, 3981, 3590, 3196, 2801, 2404, 2006, 1606, 1205, 804, 402, 0};
/* the poles' radius r and r^2 (Q14) of the bandwidths 70 100 160 250 (F1..F4) and 1000 Hz (the noise band), at
 * TTS_RATE: exp(-pi BW / 22050) */
static const int16_t TS_R[5][2] = {{16221, 16060}, {16152, 15924}, {16015, 15654}, {15811, 15257}, {14208, 12322}};

static int32_t ts_cos(uint32_t hz)                     /* cos(2 pi hz / TTS_RATE), Q14, hz < TTS_RATE / 2 */
{
    uint32_t u = hz * 65536u / TTS_RATE, neg = 0, i, f;   /* u: a turn = 65536 */
    if (u >= 32768u)
        u = 32767u;
    if (u > 16384u) {
        u = 32768u - u;
        neg = 1;
    }
    i = u >> 8;
    f = u & 255u;
    {
        int32_t c = TS_COS[i] + (i < 64u ? ((TS_COS[i + 1u] - TS_COS[i]) * (int32_t)f) >> 8 : 0);
        return neg ? -c : c;
    }
}
static void ts_tune(ts_res_t *r, uint32_t hz, uint32_t bw, int band)   /* band: zero at DC (the noise band) */
{
    int32_t rq = TS_R[bw][0];
    r->b = (2 * rq * ts_cos(hz)) >> 14;
    r->c = -TS_R[bw][1];
    r->a = band ? 16384 - rq : 16384 - r->b - r->c;    /* band: about 1 at the peak; else 1 at DC */
}
static inline int32_t ts_run(ts_res_t *r, int32_t x)
{
    int32_t y = (int32_t)(((int64_t)r->a * x + (int64_t)r->b * r->y1 + (int64_t)r->c * r->y2) >> 14);
    r->y2 = r->y1;
    r->y1 = y;
    return y;
}

static struct {
    ts_res_t r[4], rf;                     /* F1..F4 in cascade, the noise band */
    int32_t f[3], ft[3];                   /* formants now and their targets, Hz */
    int32_t f0, f0t;                       /* pitch, Hz * 16 */
    int32_t av, an, avt, ant;              /* voicing, noise: now (smoothed a sample at a time) and target, Q15 */
    int32_t gl, nprev, fx2;                /* the glottal source's low pass; noise before; the band's x[n-2], x[n-1] */
    int32_t fx1;
    uint32_t ph, inc, rnd;                 /* the glottal phase and its step; the noise generator */
    uint32_t smp, left;                    /* samples left of the frame, frames left of the segment */
    uint8_t nf, slow;
    uint32_t racc;                         /* tts_render_at: the place between s0 and s1, Q16 */
    int32_t s0, s1;
} ts_sy;

static void ts_segment(void)                           /* the next segment off the queue (the audio side) */
{
    const ts_ph_t *p;
    ts_seg_t e;
    if (ts_qr == ts_qw) {                              /* nothing: fade out where it is */
        ts_sy.avt = ts_sy.ant = 0;
        return;
    }
    e = ts_q[ts_qr % TTS_QN];
    ts_qr = ts_qr + 1u;
    p = &TS_TAB[e.ph];
    ts_sy.left = e.dur;
    ts_sy.f0t = (int32_t)e.f0 * 32;
    if (!(p->fl & TS_KEEP)) {
        const ts_ph_t *t = p;
        if ((p->fl & TS_NEXT) && ts_qr != ts_qw)       /* HH, aspiration: the formants of what follows */
            t = &TS_TAB[ts_q[ts_qr % TTS_QN].ph];
        if (!(t->fl & (TS_KEEP | TS_NEXT))) {
            ts_sy.ft[0] = t->f1 * 10;
            ts_sy.ft[1] = t->f2 * 10;
            ts_sy.ft[2] = (t->f3 + 100) * 10;
        }
    }
    ts_sy.avt = p->av * 520;
    ts_sy.ant = p->an * 520;
    ts_sy.nf = p->nf;
    ts_sy.slow = (p->fl & TS_SLOW) != 0;
}
static void ts_frame(void)
{
    uint32_t k;
    if (ts_gen != ts_seen) {                           /* flushed: on at the new speech */
        ts_seen = ts_gen;
        ts_qr = ts_flush_to;
        ts_sy.left = 0;
    }
    if (!ts_sy.left)
        ts_segment();
    if (ts_sy.left)
        ts_sy.left--;
    for (k = 0; k < 3u; k++) {
        ts_sy.f[k] += (ts_sy.ft[k] - ts_sy.f[k]) / (ts_sy.slow ? 3 : 2);
        ts_tune(&ts_sy.r[k], (uint32_t)ts_sy.f[k], k, 0);
    }
    if (!ts_sy.f0)
        ts_sy.f0 = ts_sy.f0t;
    ts_sy.f0 += (ts_sy.f0t - ts_sy.f0) / 4;
    ts_sy.inc = (uint32_t)ts_sy.f0 * 12174u;                 /* 2^32 / 22050 / 16 per Hz * 16 */
    if (ts_sy.nf && ts_sy.nf != 255u)
        ts_tune(&ts_sy.rf, ts_sy.nf * 100u, 4, 1);
}
static int32_t ts_sample(void)
{
    int32_t x, n, saw;
    if (!ts_sy.smp) {
        ts_frame();
        ts_sy.smp = TS_FRAME;
    }
    ts_sy.smp--;
    ts_sy.av += (ts_sy.avt - ts_sy.av) >> 5;
    ts_sy.an += (ts_sy.ant - ts_sy.an) >> 5;
    ts_sy.ph += ts_sy.inc;
    saw = (int32_t)(ts_sy.ph >> 17) - 16384;              /* the glottal pulse: a ramp, closing at the wrap */
    ts_sy.gl += (saw - ts_sy.gl) >> 1;
    ts_sy.rnd ^= ts_sy.rnd << 13;
    ts_sy.rnd ^= ts_sy.rnd >> 17;
    ts_sy.rnd ^= ts_sy.rnd << 5;
    n = ((int32_t)(ts_sy.rnd >> 18) - 8192) * ts_sy.an >> 15;
    x = ts_sy.gl * ts_sy.av >> 15;
    if (!ts_sy.nf) {                                      /* aspiration: through the vocal tract */
        x += n;
        n = 0;
    } else if (ts_sy.nf == 255u) {                        /* flat (F, TH, the lips' bursts): tilted up a little */
        int32_t d = n - ts_sy.nprev;
        ts_sy.nprev = n;
        n = d;
    } else {                                           /* a band: y = a (x - x[n-2]) + b y1 + c y2 */
        int32_t y = (int32_t)(((int64_t)ts_sy.rf.a * (n - ts_sy.fx2) + (int64_t)ts_sy.rf.b * ts_sy.rf.y1 +
                               (int64_t)ts_sy.rf.c * ts_sy.rf.y2) >> 14);
        ts_sy.fx2 = ts_sy.fx1;
        ts_sy.fx1 = n;
        ts_sy.rf.y2 = ts_sy.rf.y1;
        ts_sy.rf.y1 = y;
        n = y * 6;                                     /* (S, SH: about 9 dB under a vowel) */
    }
    x = ts_run(&ts_sy.r[0], x);
    x = ts_run(&ts_sy.r[1], x);
    x = ts_run(&ts_sy.r[2], x);
    x = ts_run(&ts_sy.r[3], x);
    return x + n;
}
static int ts_quiet(void)
{
    return ts_qr == ts_qw && ts_gen == ts_seen && !ts_sy.left && ts_sy.av < 64 && ts_sy.an < 64;
}
static int32_t ts_out(void)                            /* a sample, at the volume, clipped */
{
    int32_t s = ts_sample() * (int32_t)ts_vol >> 10;
    return s > 32767 ? 32767 : s < -32768 ? -32768 : s;
}

uint32_t tts_render(int16_t *out, uint32_t n)
{
    uint32_t i;
    if (ts_quiet()) {
        for (i = 0; i < n; i++)
            out[i] = 0;
        return 0;
    }
    for (i = 0; i < n; i++)
        out[i] = (int16_t)ts_out();
    return n;
}
uint32_t tts_render_at(int16_t *out, uint32_t n, uint32_t rate)
{
    uint32_t i, step = (TTS_RATE << 16) / (rate ? rate : TTS_RATE);
    if (ts_quiet() && !ts_sy.s0 && !ts_sy.s1) {
        for (i = 0; i < n; i++)
            out[i] = 0;
        return 0;
    }
    for (i = 0; i < n; i++) {
        while (ts_sy.racc >= 65536u) {
            ts_sy.s0 = ts_sy.s1;
            ts_sy.s1 = ts_quiet() ? 0 : ts_out();
            ts_sy.racc -= 65536u;
        }
        out[i] = (int16_t)(ts_sy.s0 + ((ts_sy.s1 - ts_sy.s0) * (int32_t)(ts_sy.racc >> 1) >> 15));
        ts_sy.racc += step;
    }
    return n;
}

/* ------------------------------------------------------ text -> phonemes --- */
typedef struct { char p[TS_MAXPH]; uint32_t n; } ts_buf_t;
static void ts_put(ts_buf_t *b, const char *s)
{
    while (*s && b->n < TS_MAXPH)
        b->p[b->n++] = *s++;
}
static void ts_gap(ts_buf_t *b, char c)                /* a word gap ' ', a pause ',' or '.' (the longer one wins) */
{
    char *l;
    if (!b->n)
        return;
    l = &b->p[b->n - 1u];
    if (*l == ' ' || *l == ',' || *l == '.') {
        if (c == '.' || (c == ',' && *l == ' '))
            *l = c;
        return;
    }
    if (b->n < TS_MAXPH)
        b->p[b->n++] = c;
}
static int ts_up(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static int ts_alpha(int c) { c = ts_up(c); return c >= 'A' && c <= 'Z'; }
static int ts_digit(int c) { return c >= '0' && c <= '9'; }
static int ts_in(int c, const char *set) { while (*set) if (*set++ == c) return 1; return 0; }
static int ts_vowel(int c) { return ts_in(c, "AEIOU"); }
static int ts_cons(int c) { return c >= 'A' && c <= 'Z' && !ts_vowel(c); }

/* the rules on one word: w = " WORD " (capitals) */
static char ts_at(const char *w, int32_t len, int32_t p) { return p < 0 || p >= len ? ' ' : w[p]; }
static int ts_left(const char *w, int32_t len, int32_t p, const char *c, int32_t cl)
{
    while (cl-- > 0) {
        char k = c[cl], x = ts_at(w, len, p);
        switch (k) {
        case ' ': if (ts_alpha(x)) return 0; p--; break;
        case '#': if (!ts_vowel(x)) return 0; while (ts_vowel(ts_at(w, len, p))) p--; break;
        case ':': while (ts_cons(ts_at(w, len, p))) p--; break;
        case '^': if (!ts_cons(x)) return 0; p--; break;
        case '.': if (!ts_in(x, "BDVGJLMNRWZ")) return 0; p--; break;
        case '+': if (!ts_in(x, "EIY")) return 0; p--; break;
        case '&': case '@':
            if (x == 'H' && ts_in(ts_at(w, len, p - 1), k == '&' ? "CS" : "TCS")) p -= 2;
            else if (ts_in(x, k == '&' ? "SCGZXJ" : "TSRDLZNJ")) p--;
            else return 0;
            break;
        default: if (x != k) return 0; p--; break;
        }
    }
    return 1;
}
static int ts_right(const char *w, int32_t len, int32_t p, const char *c, int32_t cl)
{
    int32_t i;
    for (i = 0; i < cl; i++) {
        char k = c[i], x = ts_at(w, len, p);
        switch (k) {
        case ' ': if (ts_alpha(x)) return 0; p++; break;
        case '#': if (!ts_vowel(x)) return 0; while (ts_vowel(ts_at(w, len, p))) p++; break;
        case ':': while (ts_cons(ts_at(w, len, p))) p++; break;
        case '^': if (!ts_cons(x)) return 0; p++; break;
        case '.': if (!ts_in(x, "BDVGJLMNRWZ")) return 0; p++; break;
        case '+': if (!ts_in(x, "EIY")) return 0; p++; break;
        case '%':                                      /* E ER ES ED ELY ING */
            if (x == 'E') {
                p++;
                x = ts_at(w, len, p);
                if (x == 'L' && ts_at(w, len, p + 1) == 'Y') p += 2;
                else if (ts_in(x, "RSD")) p++;
            } else if (x == 'I' && ts_at(w, len, p + 1) == 'N' && ts_at(w, len, p + 2) == 'G') {
                p += 3;
            } else {
                return 0;
            }
            break;
        case '&': case '@':
            if (ts_in(x, k == '&' ? "CS" : "TCS") && ts_at(w, len, p + 1) == 'H') p += 2;
            else if (ts_in(x, k == '&' ? "SCGZXJ" : "TSRDLZNJ")) p++;
            else return 0;
            break;
        default: if (x != k) return 0; p++; break;
        }
    }
    return 1;
}
static void ts_rules(ts_buf_t *b, const char *w, int32_t len)
{
    int32_t i = 1;
    while (i < len - 1) {
        const char *r = TS_RULES[w[i] - 'A'];
        int32_t step = 1;
        while (*r) {
            const char *l = r, *m, *rc, *o;
            int32_t ll, ml, rl, ol, k;
            while (*r != '[') r++;
            ll = (int32_t)(r - l);
            m = ++r;
            while (*r != ']') r++;
            ml = (int32_t)(r - m);
            rc = ++r;
            while (*r != '=') r++;
            rl = (int32_t)(r - rc);
            o = ++r;
            while (*r && *r != '|') r++;
            ol = (int32_t)(r - o);
            if (*r)
                r++;
            for (k = 0; k < ml && ts_at(w, len, i + k) == m[k]; k++)
                ;
            if (k < ml || !ts_left(w, len, i - 1, l, ll) || !ts_right(w, len, i + ml, rc, rl))
                continue;
            for (k = 0; k < ol && b->n < TS_MAXPH; k++)   /* (a consonant twice, "TT": once) */
                if (!b->n || b->p[b->n - 1u] != o[k] || TS_TAB[ts_idx(o[k])].fl & TS_V)
                    b->p[b->n++] = o[k];
            step = ml;
            break;
        }
        i += step;
    }
}

/* the words list (tts_dict), as the FM-1 Screen Reader reads a words file (fm1-reader web/words.js): at the start of
 * a word, every entry; it matches whole words, capitals or not; "#" takes a number (a sign, digits, a decimal point),
 * "*" a word, dropped; the longest match wins, the earlier one when two match as much */
static int ts_an(int c) { return ts_alpha(c) || ts_digit(c); }
static uint32_t ts_match(const char *s, const char *k, const char **nb, uint32_t *nl)   /* matched at s, 0: none */
{
    const char *p = s, *b;
    uint32_t nn = 0;
    for (; *k; k++) {
        b = p;
        if (*k == '#') {
            if (*p == '-' || *p == '+')
                p++;
            while (ts_digit(*p) || (*p == '.' && ts_digit(p[1])))
                p++;
            if (p == b || !ts_digit(p[-1]))
                return 0;
            if (nn < 3u) {
                nb[nn] = b;
                nl[nn++] = (uint32_t)(p - b);
            }
        } else if (*k == '*') {
            while (ts_an(*p))
                p++;
            if (p == b)
                return 0;
        } else if (*p && ts_up(*p) == ts_up(*k)) {
            p++;
        } else {
            return 0;
        }
    }
    return ts_an(*p) && ts_an(p[-1]) ? 0u : (uint32_t)(p - s);   /* (whole: not the start of a longer word) */
}
static const char *ts_entry(const char *s, uint32_t *len, const char **nb, uint32_t *nl)   /* the best: its words */
{
    const char *const *d = ts_dict_p, *said = 0;
    const char *b[3];
    uint32_t l[3], m, best = 0, i;
    for (; d && d[0]; d += 2)
        if ((m = ts_match(s, d[0], b, l)) > best) {
            best = m;
            said = d[1];
            for (i = 0; i < 3u; i++)
                nb[i] = b[i], nl[i] = l[i];
        }
    *len = best;
    return said;
}

/* text -> ts_x: the words list's words put in; C#3: C sharp 3, x2: 2 times (as the reader) */
static char ts_x[TS_XN];
static void ts_expand(const char *s)
{
    const char *s0 = s, *said, *nb[3] = {0, 0, 0};
    uint32_t n = 0, len, nl[3] = {0, 0, 0}, k, i;
#define TS_X(c) (n + 1u < TS_XN ? (void)(ts_x[n++] = (char)(c)) : (void)0)
    while (*s) {
        if ((s == s0 || !ts_an(s[-1])) && ts_an(*s)) {
            if ((said = ts_entry(s, &len, nb, nl)) != 0) {
                for (k = 0; *said; said++) {                   /* its words, "#": the numbers it took */
                    if (*said != '#')
                        TS_X(*said);
                    else if (k < 3u)
                        for (i = 0; i < nl[k]; i++) TS_X(nb[k][i]);
                    k += *said == '#';
                }
                s += len;
                continue;
            }
            if (*s >= 'A' && *s <= 'G' && s[1] == '#') {           /* C#3: C sharp 3 */
                const char *w = " SHARP ";
                TS_X(*s);
                while (*w) TS_X(*w++);
                s += 2;
                continue;
            }
            if (*s == 'x' && ts_digit(s[1])) {                     /* x2: 2 times */
                const char *e = s + 1;
                while (ts_digit(*e))
                    e++;
                if (!ts_an(*e)) {
                    const char *w = e - s == 2 && s[1] == '1' ? " TIME" : " TIMES";
                    for (s++; s < e; s++) TS_X(*s);
                    while (*w) TS_X(*w++);
                    continue;
                }
            }
        }
        TS_X(*s);
        s++;
    }
    ts_x[n] = 0;
#undef TS_X
}

static void ts_number(ts_buf_t *b, uint32_t v)         /* 0..9999 */
{
    if (v >= 1000u) {
        ts_number(b, v / 1000u);
        ts_gap(b, ' ');
        ts_put(b, TS_NUMBER[29]);                      /* thousand */
        ts_gap(b, ' ');
        if (!(v %= 1000u))
            return;
    }
    if (v >= 100u) {
        ts_put(b, TS_NUMBER[v / 100u]);
        ts_gap(b, ' ');
        ts_put(b, TS_NUMBER[28]);                      /* hundred */
        ts_gap(b, ' ');
        if (!(v %= 100u))
            return;
    }
    if (v >= 20u) {
        ts_put(b, TS_NUMBER[18u + v / 10u]);
        ts_gap(b, ' ');
        if (!(v %= 10u))
            return;
    }
    ts_put(b, TS_NUMBER[v]);
    ts_gap(b, ' ');
}

static void ts_word(ts_buf_t *b, const char *s, uint32_t n)   /* a run of letters */
{
    char w[34];
    uint32_t i, k, vowels = 0;
    w[0] = ' ';
    for (i = k = 0; i < n && k < 31u; i++)             /* (apostrophes out: "DON'T" is DONT) */
        if (ts_alpha(s[i])) {
            w[++k] = (char)ts_up(s[i]);
            vowels += ts_in(w[k], "AEIOUY");
        }
    n = k;
    w[n + 1u] = ' ';
    if (n == 1u || !vowels) {                          /* "B", "LFO" without the dictionary: spelled */
        for (i = 0; i < n; i++) {
            ts_put(b, TS_LETTER[w[i + 1u] - 'A']);
            ts_gap(b, ' ');
        }
        return;
    }
    ts_rules(b, w, (int32_t)n + 2);
    ts_gap(b, ' ');
}
static void ts_text(ts_buf_t *b, const char *s)
{
    while (*s) {
        const char *t, *e;
        while (*s == ' ' || *s == '[' || *s == ']' || *s == '\t' || *s == '\n')
            s++;
        if (!*s)
            break;
        for (e = s; *e && *e != ' ' && *e != '[' && *e != ']' && *e != '\t' && *e != '\n'; e++)
            ;
        for (t = s; t < e;) {
            char c = *t;
            if (ts_alpha(c)) {
                const char *w = t;
                while (t < e && (ts_alpha(*t) || *t == '\''))
                    t++;
                ts_word(b, w, (uint32_t)(t - w));
            } else if (ts_digit(c)) {
                uint32_t v = 0, nd = 0;
                const char *d = t;
                while (t < e && ts_digit(*t))
                    v = v * 10u + (uint32_t)(*t++ - '0'), nd++;
                if (nd > 4u) {                         /* long numbers: digit by digit */
                    for (; d < t; d++) {
                        ts_put(b, TS_NUMBER[*d - '0']);
                        ts_gap(b, ' ');
                    }
                } else {
                    ts_number(b, v);
                }
                if (t + 1 < e && *t == '.' && ts_digit(t[1])) {   /* "0.4": point four */
                    ts_put(b, TS_NUMBER[32]);
                    ts_gap(b, ' ');
                    for (t++; t < e && ts_digit(*t); t++) {
                        ts_put(b, TS_NUMBER[*t - '0']);
                        ts_gap(b, ' ');
                    }
                }
            } else {
                const char *w = 0;
                if ((c == '-' || c == '+') && t + 1 < e && ts_digit(t[1]))
                    w = TS_NUMBER[c == '-' ? 30 : 31];  /* minus, plus */
                else if (c == '%')
                    w = TS_NUMBER[33];
                else if (c == '&')
                    w = TS_NUMBER[34];
                if (w) {
                    ts_put(b, w);
                    ts_gap(b, ' ');
                } else if (c == ',' || c == ';' || c == ':') {
                    ts_gap(b, ',');
                } else if (c == '.' || c == '!' || c == '?') {
                    ts_gap(b, '.');
                } else {
                    ts_gap(b, ' ');
                }
                t++;
            }
        }
        s = e;
    }
}

/* ---------------------------------------------------- the main loop's side --- */
static uint32_t ts_dur(uint32_t ph)
{
    uint32_t d = TS_TAB[ph].dur * 100u / ts_rate;
    return d ? d : 1u;
}
int tts_say(const char *text, int flush)
{
    ts_buf_t b;
    uint32_t i, total = 0, t = 0, w, r, room, word_start = 1, ok = 1;
    b.n = 0;
    ts_expand(text);
    ts_text(&b, ts_x);
    for (i = 0; i < b.n; i++) {                        /* the length, for the pitch's fall over it */
        uint32_t p = ts_idx(b.p[i]);
        for (;;) {
            total += ts_dur(p);
            if (!TS_TAB[p].nx)
                break;
            p = ts_idx(TS_TAB[p].nx);
        }
    }
    if (flush) {
        ts_flush_to = ts_qw;
        TTS_BARRIER();
        ts_gen = ts_gen + 1u;
    }
    w = ts_qw;
    r = ts_gen != ts_seen ? ts_flush_to : ts_qr;       /* (a flush still to be taken: its place is free) */
    room = TTS_QN - (w - r);
    for (i = 0; i < b.n; i++) {
        uint32_t p = ts_idx(b.p[i]);
        if (b.p[i] == ' ' || b.p[i] == ',' || b.p[i] == '.')
            word_start = 1;
        for (;;) {
            uint32_t d = ts_dur(p), f0;
            int32_t hz = (int32_t)ts_pitch * 11 / 10 - (int32_t)(ts_pitch * 25u / 100u * t / (total ? total : 1u));
            if ((TS_TAB[p].fl & TS_V) && word_start) { /* a word's first vowel: up (a stress, of sorts) */
                hz += (int32_t)ts_pitch / 10;
                word_start = 0;
            }
            f0 = (uint32_t)(hz < 40 ? 40 : hz > 500 ? 500 : hz) / 2u;
            if (!room) {
                ok = 0;
                break;
            }
            ts_q[w % TTS_QN] = (ts_seg_t){(uint8_t)p, (uint8_t)(d > 255u ? 255u : d), (uint8_t)f0};
            w++;
            room--;
            t += d;
            if (!TS_TAB[p].nx)
                break;
            p = ts_idx(TS_TAB[p].nx);
        }
    }
    TTS_BARRIER();
    ts_qw = w;
    return ok;
}
void tts_stop(void)
{
    ts_flush_to = ts_qw;
    TTS_BARRIER();
    ts_gen = ts_gen + 1u;
}
int tts_busy(void) { return !ts_quiet(); }
void tts_dict(const char *const *pairs) { ts_dict_p = pairs; }
void tts_voice(uint32_t rate, uint32_t pitch, uint32_t volume)
{
    ts_rate = rate < 50u ? 50u : rate > 300u ? 300u : rate;
    if (pitch)
        ts_pitch = pitch < 60u ? 60u : pitch > 200u ? 200u : pitch;
    ts_vol = volume > 256u ? 256u : volume;
}
void tts_init(void)
{
    uint32_t k;
    for (k = 0; k < 3u; k++)
        ts_sy.f[k] = ts_sy.ft[k] = 500 + 1000 * (int32_t)k;
    ts_tune(&ts_sy.r[3], 3300u, 3, 0);                    /* F4: fixed */
    ts_sy.rnd = 0x2545F491u;
    ts_sy.racc = 65536u;
}
