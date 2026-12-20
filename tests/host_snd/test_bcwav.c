/* Host tests for bcwav.c: synthetic CWAV/DARC files built in memory, decoded output checked against reference
 * decoders written separately below (different code structure on purpose), malformed input must be rejected
 * without any out-of-bounds access (run under ASan/UBSan), plus random mutations. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bcwav.h"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #c); } } while (0)
#define CHECK_EQ(a, b) do { long long _a = (long long)(a), _b = (long long)(b); checks++; \
    if (_a != _b) { fails++; fprintf(stderr, "%s:%d: %s == %s failed (%lld vs %lld)\n", __FILE__, __LINE__, #a, #b, _a, _b); } } while (0)

/* deterministic PRNG (xorshift32) */
static uint32_t rng = 0x12345678u;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

static void w16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void w32(uint8_t *p, uint32_t v) { w16(p, v); w16(p + 2, v >> 16); }
static uint32_t r32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* ---------------- reference decoders (independent of bcwav.c) ---------------- */
static const int REF_STEPS[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
    118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
    1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
    6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767};

static void ref_ima(const uint8_t *in, size_t n, int pred, int idx, int16_t *out) {
    for (size_t k = 0; k < n; k++) {
        int nib = (in[k >> 1] >> ((k & 1) * 4)) & 15, mag = nib & 7, step = REF_STEPS[idx];
        int diff = step >> 3, s = step;
        for (int bit = 4; bit; bit >>= 1, s >>= 1)
            if (mag & bit) diff += s;
        pred += (nib & 8) ? -diff : diff;
        pred = pred < -32768 ? -32768 : pred > 32767 ? 32767 : pred;
        idx += mag < 4 ? -1 : (mag - 3) * 2;
        idx = idx < 0 ? 0 : idx > 88 ? 88 : idx;
        out[k] = (int16_t)pred;
    }
}

static long long floordiv(long long a, long long b) { long long q = a / b; return (a % b != 0 && (a < 0) != (b < 0)) ? q - 1 : q; }

static void ref_dsp(const uint8_t *in, size_t n, const int16_t *coef, int h1, int h2, int16_t *out) {
    for (size_t k = 0; k < n; k++) {
        const uint8_t *fr = in + (k / 14) * 8;
        int s = (int)(k % 14), hdr = fr[0];
        int raw = (fr[1 + s / 2] >> ((s & 1) ? 0 : 4)) & 15;
        int nib = raw < 8 ? raw : raw - 16;
        long long v = (long long)nib * (1LL << (hdr & 15)) * 2048 + 1024 + (long long)coef[(hdr >> 4) * 2] * h1 +
                      (long long)coef[(hdr >> 4) * 2 + 1] * h2;
        v = floordiv(v, 2048);
        if (v > 32767) v = 32767;
        if (v < -32768) v = -32768;
        h2 = h1;
        h1 = (int)v;
        out[k] = (int16_t)v;
    }
}

/* ---------------- CWAV builder ---------------- */
typedef struct {
    int enc, loop, channels;
    uint32_t rate, frames;
    const uint8_t *data;   /* per-channel sample bytes (same for every channel) */
    size_t data_len;
    int16_t coef[16], yn1, yn2;
    int16_t ima_pred;
    uint8_t ima_idx;
} Spec;

/* returns malloc'd file of exactly *len bytes */
static uint8_t *build_cwav(const Spec *sp, size_t *len) {
    const size_t info_off = 0x40;
    size_t ch = (size_t)sp->channels;
    size_t ci_base = 0x20 + ch * 8;                  /* channel infos right after the reference table */
    size_t ad_base = ci_base + ch * 0x14;           /* ADPCM infos after the channel infos */
    size_t ad_sz = sp->enc == BCWAV_DSP_ADPCM ? 0x30 : sp->enc == BCWAV_IMA_ADPCM ? 8 : 0;
    size_t info_sz = (ad_base + ch * ad_sz + 0x1F) & ~(size_t)0x1F;
    size_t data_off = info_off + info_sz;
    size_t chstride = (sp->data_len + 0x1F) & ~(size_t)0x1F;
    size_t data_sz = 8 + ch * chstride;
    size_t total = data_off + data_sz;
    uint8_t *b = calloc(1, total);
    memcpy(b, "CWAV", 4);
    w16(b + 4, 0xFEFF);
    w16(b + 6, 0x40);
    w32(b + 8, 0x02010000);
    w32(b + 0xC, (uint32_t)total);
    w16(b + 0x10, 2);
    w16(b + 0x14, 0x7000); w32(b + 0x18, (uint32_t)info_off); w32(b + 0x1C, (uint32_t)info_sz);
    w16(b + 0x20, 0x7001); w32(b + 0x24, (uint32_t)data_off); w32(b + 0x28, (uint32_t)data_sz);
    uint8_t *in = b + info_off;
    memcpy(in, "INFO", 4);
    w32(in + 4, (uint32_t)info_sz);
    in[8] = (uint8_t)sp->enc;
    in[9] = (uint8_t)sp->loop;
    w32(in + 0xC, sp->rate);
    w32(in + 0x10, 0);
    w32(in + 0x14, sp->frames);
    w32(in + 0x1C, (uint32_t)ch);
    for (size_t c = 0; c < ch; c++) {
        size_t ci = ci_base + c * 0x14;
        w16(in + 0x20 + c * 8, 0x7100);
        w32(in + 0x24 + c * 8, (uint32_t)(ci - 0x1C));
        w16(in + ci, 0x1F00);
        w32(in + ci + 4, (uint32_t)(c * chstride));
        if (ad_sz) {
            size_t ai = ad_base + c * ad_sz;
            w16(in + ci + 8, sp->enc == BCWAV_DSP_ADPCM ? 0x0300 : 0x0301);
            w32(in + ci + 0xC, (uint32_t)(ai - ci));
            if (sp->enc == BCWAV_DSP_ADPCM) {
                for (int i = 0; i < 16; i++) w16(in + ai + 2 * i, (uint16_t)sp->coef[i]);
                w16(in + ai + 0x20, sp->data_len ? sp->data[0] : 0);
                w16(in + ai + 0x22, (uint16_t)sp->yn1);
                w16(in + ai + 0x24, (uint16_t)sp->yn2);
            } else {
                w16(in + ai, (uint16_t)sp->ima_pred);
                in[ai + 2] = sp->ima_idx;
            }
        } else {
            w32(in + ci + 0xC, 0xFFFFFFFFu);
        }
        memcpy(b + data_off + 8 + c * chstride, sp->data, sp->data_len);
    }
    memcpy(b + data_off, "DATA", 4);
    w32(b + data_off + 4, (uint32_t)data_sz);
    *len = total;
    return b;
}

/* parse + decode a buffer copied to an exact-size allocation (so ASan sees any overread) */
static long parse_decode(const uint8_t *src, size_t len, BcwavInfo *wi, int16_t **pcm) {
    uint8_t *buf = malloc(len ? len : 1);
    memcpy(buf, src, len);
    int rc = bcwav_parse(buf, len, wi);
    long n = rc;
    *pcm = NULL;
    if (rc == BCWAV_OK) {
        CHECK(wi->frames >= 1 && wi->frames <= BCWAV_MAX_FRAMES);
        CHECK(wi->data >= buf && wi->data + wi->data_size <= buf + len);
        *pcm = malloc(wi->frames * sizeof(int16_t));
        n = bcwav_decode(wi, *pcm, wi->frames);
        if (n >= 0) CHECK_EQ(n, wi->frames);
    }
    free(buf);   /* wi->data now dangles: callers only use *pcm */
    return n;
}

/* ---------------- tests ---------------- */
static void test_pcm16(void) {
    int16_t s[100];
    uint8_t d[200];
    for (int i = 0; i < 100; i++) { s[i] = (int16_t)(i * 655 - 32000); w16(d + 2 * i, (uint16_t)s[i]); }
    Spec sp = {.enc = BCWAV_PCM16, .channels = 2, .rate = 32728, .frames = 100, .data = d, .data_len = sizeof d};
    size_t len;
    uint8_t *f = build_cwav(&sp, &len);
    BcwavInfo wi;
    int16_t *pcm;
    CHECK_EQ(parse_decode(f, len, &wi, &pcm), 100);
    CHECK_EQ(wi.encoding, BCWAV_PCM16);
    CHECK_EQ(wi.rate, 32728);
    CHECK_EQ(wi.channels, 2);
    if (pcm) CHECK(!memcmp(pcm, s, sizeof s));
    free(pcm);
    /* decode into a smaller buffer: only max samples written */
    CHECK_EQ(bcwav_parse(f, len, &wi), BCWAV_OK);
    int16_t small[10];
    CHECK_EQ(bcwav_decode(&wi, small, 10), 10);
    CHECK(!memcmp(small, s, sizeof small));
    /* trailing bytes after the file are accepted */
    uint8_t *g = calloc(1, len + 64);
    memcpy(g, f, len);
    CHECK_EQ(bcwav_parse(g, len + 64, &wi), BCWAV_OK);
    free(g);
    free(f);
}

static void test_pcm8(void) {
    uint8_t d[5] = {0x00, 0x7F, 0x80, 0xFF, 0x01};
    const int16_t want[5] = {0, 127 * 256, -128 * 256, -256, 256};
    Spec sp = {.enc = BCWAV_PCM8, .channels = 1, .rate = 8000, .frames = 5, .data = d, .data_len = 5};
    size_t len;
    uint8_t *f = build_cwav(&sp, &len);
    BcwavInfo wi;
    int16_t *pcm;
    CHECK_EQ(parse_decode(f, len, &wi, &pcm), 5);
    if (pcm) CHECK(!memcmp(pcm, want, sizeof want));
    free(pcm);
    free(f);
}

static void test_ima_known(void) {
    /* hand-computed: pred 0, index 0, byte 0x74 -> low nibble 4: step 7, diff 0+7 = 7 -> 7, index 2;
     * high nibble 7: step 9, diff 1+9+4+2 = 16 -> 23 */
    const uint8_t d[1] = {0x74};
    int16_t o[2];
    CHECK_EQ(bcwav_decode_ima(d, 1, 0, 0, o, 2), 2);
    CHECK_EQ(o[0], 7);
    CHECK_EQ(o[1], 23);
    /* clamping at the top: pred 32760, nibble 7 at index 88 */
    const uint8_t e[1] = {0x07};
    CHECK_EQ(bcwav_decode_ima(e, 1, 32760, 88, o, 1), 1);
    CHECK_EQ(o[0], 32767);
    const uint8_t g[1] = {0x0F};
    CHECK_EQ(bcwav_decode_ima(g, 1, -32760, 88, o, 1), 1);
    CHECK_EQ(o[0], -32768);
    /* output never exceeds the input: 3 bytes = 6 samples even if 10 asked */
    int16_t p[10];
    const uint8_t h[3] = {1, 2, 3};
    CHECK_EQ(bcwav_decode_ima(h, 3, 0, 0, p, 10), 6);
}

static void test_ima_random(void) {
    for (int t = 0; t < 200; t++) {
        uint32_t frames = 1 + rnd() % 3000;
        size_t dl = (frames + 1) / 2;
        uint8_t *d = malloc(dl);
        for (size_t i = 0; i < dl; i++) d[i] = (uint8_t)rnd();
        Spec sp = {.enc = BCWAV_IMA_ADPCM, .channels = 1 + (int)(rnd() % 2), .rate = 32728, .frames = frames, .data = d,
                   .data_len = dl, .ima_pred = (int16_t)rnd(), .ima_idx = (uint8_t)(rnd() % 89)};
        size_t len;
        uint8_t *f = build_cwav(&sp, &len);
        BcwavInfo wi;
        int16_t *pcm, *ref = malloc(frames * 2);
        ref_ima(d, frames, sp.ima_pred, sp.ima_idx, ref);
        CHECK_EQ(parse_decode(f, len, &wi, &pcm), frames);
        if (pcm) CHECK(!memcmp(pcm, ref, frames * 2));
        free(pcm); free(ref); free(f); free(d);
    }
}

static void test_dsp_known(void) {
    int16_t coef[16] = {2048, 0};   /* predictor 0: y = x + 1.0 * yn1 */
    int16_t o[4];
    const uint8_t a[2] = {0x00, 0x1F};   /* scale 1: +1 -> (2048+1024)>>11 = 1; -1 -> (-2048+1024+2048)>>11 = 0 */
    CHECK_EQ(bcwav_decode_dsp(a, 2, coef, 0, 0, o, 2), 2);
    CHECK_EQ(o[0], 1);
    CHECK_EQ(o[1], 0);
    const uint8_t b[2] = {0x02, 0x2E};   /* scale 4: +2 -> (16384+1024)>>11 = 8; -2 -> (-16384+1024+16384)>>11 = 0 */
    CHECK_EQ(bcwav_decode_dsp(b, 2, coef, 0, 0, o, 2), 2);
    CHECK_EQ(o[0], 8);
    CHECK_EQ(o[1], 0);
    int16_t zero[16] = {0};
    const uint8_t c[2] = {0x00, 0xF0};   /* -1 with no history: (-2048+1024)>>11 = floor(-0.5) = -1 */
    CHECK_EQ(bcwav_decode_dsp(c, 2, zero, 0, 0, o, 1), 1);
    CHECK_EQ(o[0], -1);
    /* predictor index 8..15 in a corrupt header must not read past coef[16] (masked); just must not crash */
    const uint8_t d[8] = {0xFC, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77};
    int16_t p[14];
    CHECK_EQ(bcwav_decode_dsp(d, 8, coef, 32767, -32768, p, 14), 14);
    /* partial frame: 3 bytes = header + 2 data bytes = 4 samples */
    CHECK_EQ(bcwav_decode_dsp(d, 3, coef, 0, 0, p, 14), 4);
}

static void test_dsp_random(void) {
    for (int t = 0; t < 200; t++) {
        uint32_t frames = 1 + rnd() % 3000;
        size_t dl = (frames + 13) / 14 * 8;
        uint8_t *d = malloc(dl);
        for (size_t i = 0; i < dl; i++) d[i] = (uint8_t)rnd();
        for (size_t i = 0; i < dl; i += 8) d[i] &= 0x7F;   /* valid predictor index 0..7 (encoder output) */
        Spec sp = {.enc = BCWAV_DSP_ADPCM, .channels = 1, .rate = 32000, .frames = frames, .data = d, .data_len = dl,
                   .yn1 = (int16_t)rnd(), .yn2 = (int16_t)rnd()};
        for (int i = 0; i < 16; i++) sp.coef[i] = (int16_t)(rnd() % 8192 - 4096);
        if (t == 0) {   /* a typical-looking set */
            static const int16_t c0[16] = {1024, -512, 3584, -1536, 2048, 0, 1536, -1024, 3072, -1792, 512, 512, 2560, -768, 3840, -1920};
            memcpy(sp.coef, c0, sizeof c0);
        }
        size_t len;
        uint8_t *f = build_cwav(&sp, &len);
        BcwavInfo wi;
        int16_t *pcm, *ref = malloc(frames * 2);
        ref_dsp(d, frames, sp.coef, sp.yn1, sp.yn2, ref);
        CHECK_EQ(parse_decode(f, len, &wi, &pcm), frames);
        CHECK(!memcmp(wi.dsp_coef, sp.coef, sizeof sp.coef));
        if (pcm) CHECK(!memcmp(pcm, ref, frames * 2));
        free(pcm); free(ref); free(f); free(d);
    }
}

/* a valid IMA file for the rejection tests */
static uint8_t *good_ima(size_t *len, uint8_t *d, size_t dl) {
    for (size_t i = 0; i < dl; i++) d[i] = (uint8_t)rnd();
    Spec sp = {.enc = BCWAV_IMA_ADPCM, .channels = 2, .rate = 32728, .frames = (uint32_t)(dl * 2), .data = d, .data_len = dl,
               .ima_idx = 10};
    return build_cwav(&sp, len);
}

static int parse_copy(const uint8_t *f, size_t len) {
    uint8_t *b = malloc(len ? len : 1);
    memcpy(b, f, len);
    BcwavInfo wi;
    int rc = bcwav_parse(b, len, &wi);
    if (rc == BCWAV_OK) {
        int16_t *pcm = malloc(wi.frames * 2);
        bcwav_decode(&wi, pcm, wi.frames);
        free(pcm);
    }
    free(b);
    return rc;
}

static void test_rejects(void) {
    uint8_t d[64];
    size_t len;
    uint8_t *f = good_ima(&len, d, sizeof d);
    CHECK_EQ(parse_copy(f, len), BCWAV_OK);
    /* every truncation is rejected (the header's file size no longer fits) */
    for (size_t l = 0; l < len; l++) CHECK(parse_copy(f, l) < 0);
    BcwavInfo wi;
    CHECK_EQ(bcwav_parse(NULL, len, &wi), BCWAV_E_ARG);
    CHECK_EQ(bcwav_parse(f, len, NULL), BCWAV_E_ARG);
    int16_t o[4];
    CHECK_EQ(bcwav_decode(NULL, o, 4), BCWAV_E_ARG);

    uint8_t *g = malloc(len);
#define MUT(stmt, expect) do { memcpy(g, f, len); uint8_t *in = g + 0x40; (void)in; stmt; CHECK_EQ(parse_copy(g, len), expect); } while (0)
    MUT(g[0] = 'X', BCWAV_E_MAGIC);
    MUT(w16(g + 4, 0xFFFE), BCWAV_E_MAGIC);                          /* big-endian BOM: not for the 3DS */
    MUT(w32(g + 0xC, (uint32_t)len + 1), BCWAV_E_RANGE);             /* file size larger than the buffer */
    MUT(w16(g + 0x10, 0x7FFF), BCWAV_E_SHORT);                       /* block count beyond the header */
    MUT(w16(g + 0x6, 0xFFFF), BCWAV_E_SHORT);                        /* header size beyond the file */
    MUT(w16(g + 0x14, 0x1234), BCWAV_E_MAGIC);                       /* no INFO reference */
    MUT(w32(g + 0x18, 0xFFFFFFF0u), BCWAV_E_RANGE);                  /* INFO offset huge */
    MUT(w32(g + 0x1C, 0xFFFFFFF0u), BCWAV_E_RANGE);                  /* INFO size huge (offset+size overflow) */
    MUT(w32(g + 0x24, (uint32_t)len - 4), BCWAV_E_RANGE);            /* DATA block runs past the end */
    MUT(w32(g + 0x28, 4), BCWAV_E_SHORT);                            /* DATA block too small */
    MUT(memcpy(in, "INFX", 4), BCWAV_E_MAGIC);
    MUT(w32(in + 4, 0xFFFF), BCWAV_E_RANGE);                         /* INFO's own size > reference */
    MUT(in[8] = 7, BCWAV_E_ENC);
    MUT(w32(in + 0xC, 0), BCWAV_E_LIMIT);                            /* rate 0 */
    MUT(w32(in + 0xC, 0xFFFFFFFFu), BCWAV_E_LIMIT);
    MUT(w32(in + 0x14, 0), BCWAV_E_LIMIT);                           /* 0 frames */
    MUT(w32(in + 0x14, 0xFFFFFFFFu), BCWAV_E_LIMIT);                 /* huge frame count */
    /* channel 0 may run on into channel 1's bytes (still inside DATA); one frame more than the whole block holds: */
    MUT(w32(in + 0x14, (uint32_t)(r32(g + 0x28) - 8) * 2 + 1), BCWAV_E_DATA);
    MUT(w32(in + 0x1C, 0), BCWAV_E_LIMIT);                           /* 0 channels */
    MUT(w32(in + 0x1C, 1000), BCWAV_E_LIMIT);
    MUT(w32(in + 0x24, 0xFFFFFFF0u), BCWAV_E_RANGE);                 /* channel info offset huge */
    MUT(w32(in + 0x24, 0x7FFFFFFFu), BCWAV_E_RANGE);
    {   /* channel 0 info at 0x20+2*8 = 0x30 (INFO-relative) */
        MUT(w32(in + 0x30 + 4, 0xFFFFFFF8u), BCWAV_E_RANGE);         /* sample offset huge */
        MUT(w32(in + 0x30 + 4, 0x48), BCWAV_E_DATA);                 /* samples start too late for the frame count */
        MUT(w32(in + 0x30 + 0xC, 0xFFFFFFFFu), BCWAV_E_RANGE);       /* no ADPCM info for an ADPCM file */
        MUT(w32(in + 0x30 + 0xC, 0x7FFFFFF0u), BCWAV_E_RANGE);
    }
    MUT(in[0x58 + 2] = 89, BCWAV_E_LIMIT);                           /* IMA step index out of range (info at 0x30+2*0x14) */
#undef MUT
    free(g);
    free(f);
}

static void test_mutations(void) {
    const int encs[4] = {BCWAV_PCM8, BCWAV_PCM16, BCWAV_IMA_ADPCM, BCWAV_DSP_ADPCM};
    int ok = 0, rejected = 0;
    for (int e = 0; e < 4; e++) {
        uint8_t d[96];
        for (size_t i = 0; i < sizeof d; i++) d[i] = (uint8_t)rnd();
        uint32_t frames = encs[e] == BCWAV_PCM8 ? 96 : encs[e] == BCWAV_PCM16 ? 48 : encs[e] == BCWAV_IMA_ADPCM ? 192 : 12 * 14;
        Spec sp = {.enc = encs[e], .channels = 2, .rate = 22050, .frames = frames, .data = d, .data_len = sizeof d, .ima_idx = 3};
        for (int i = 0; i < 16; i++) sp.coef[i] = (int16_t)rnd();
        size_t len;
        uint8_t *f = build_cwav(&sp, &len);
        uint8_t *g = malloc(len);
        for (int t = 0; t < 2500; t++) {
            memcpy(g, f, len);
            int nm = 1 + (int)(rnd() % 4);
            for (int m = 0; m < nm; m++) {
                size_t at = rnd() % len;
                switch (rnd() % 3) {
                case 0: g[at] ^= (uint8_t)(1u << (rnd() % 8)); break;
                case 1: g[at] = (uint8_t)rnd(); break;
                default:   /* a whole 32-bit field: offsets/sizes */
                    if (at + 4 <= len) {
                        static const uint32_t vals[] = {0, 1, 0x7FFFFFFF, 0x80000000u, 0xFFFFFFFFu, 0xFFFFFFF0u, 0x10000, 0x40};
                        w32(g + at, (rnd() & 1) ? rnd() : vals[rnd() % 8]);
                    }
                }
            }
            size_t l = (rnd() % 8 == 0) ? rnd() % (len + 1) : len;   /* sometimes truncated as well */
            if (parse_copy(g, l) == BCWAV_OK) ok++; else rejected++;
        }
        free(g);
        free(f);
    }
    printf("  mutations: %d parsed, %d rejected, no ASan/UBSan report\n", ok, rejected);
    CHECK(ok > 0 && rejected > 0);
}

/* ---------------- DARC ---------------- */
typedef struct { const char *name; int dir; const uint8_t *data; uint32_t size; } DEnt;

static uint8_t *build_darc(const DEnt *e, int n, size_t *len) {
    /* entries: root + n; names: "" for root, then each name, UTF-16 */
    size_t names = 2;
    for (int i = 0; i < n; i++) names += 2 * (strlen(e[i].name) + 1);
    size_t toff = 0x1C, tsz = (size_t)(n + 1) * 12 + names;
    size_t doff = (toff + tsz + 0x1F) & ~(size_t)0x1F, dsz = 0;
    for (int i = 0; i < n; i++) dsz += (e[i].size + 0x1F) & ~0x1Fu;
    size_t total = doff + dsz;
    uint8_t *b = calloc(1, total);
    memcpy(b, "darc", 4);
    w16(b + 4, 0xFEFF);
    w16(b + 6, 0x1C);
    w32(b + 8, 0x01000000);
    w32(b + 0xC, (uint32_t)total);
    w32(b + 0x10, (uint32_t)toff);
    w32(b + 0x14, (uint32_t)tsz);
    w32(b + 0x18, (uint32_t)doff);
    uint8_t *t = b + toff, *nm = t + (n + 1) * 12;
    w32(t + 0, 0x01000000); w32(t + 4, 0); w32(t + 8, (uint32_t)(n + 1));
    size_t no = 2, dp = doff;
    for (int i = 0; i < n; i++) {
        uint8_t *x = t + (i + 1) * 12;
        w32(x, (uint32_t)no | (e[i].dir ? 0x01000000u : 0));
        for (size_t k = 0; e[i].name[k]; k++) w16(nm + no + 2 * k, (uint8_t)e[i].name[k]);
        no += 2 * (strlen(e[i].name) + 1);
        if (e[i].dir) { w32(x + 4, 0); w32(x + 8, (uint32_t)(n + 1)); continue; }
        w32(x + 4, (uint32_t)dp);
        w32(x + 8, e[i].size);
        memcpy(b + dp, e[i].data, e[i].size);
        dp += (e[i].size + 0x1F) & ~0x1Fu;
    }
    *len = total;
    return b;
}

static int darc_count(const uint8_t *src, size_t len, int *files) {
    uint8_t *b = malloc(len ? len : 1);
    memcpy(b, src, len);
    uint32_t idx = 0;
    char name[16];
    const uint8_t *d;
    size_t ds;
    int rc, k = 0;
    while ((rc = darc_next(b, len, &idx, name, sizeof name, &d, &ds)) == 1) {
        if (!(d >= b && d + ds <= b + len)) { fails++; fprintf(stderr, "darc entry out of the buffer\n"); }
        if (strlen(name) >= sizeof name) { fails++; fprintf(stderr, "darc name not terminated\n"); }
        if (++k > 100000) break;
    }
    free(b);
    *files = k;
    return rc;
}

static void test_darc(void) {
    const uint8_t a[5] = "abcd", c[3] = {1, 2, 3};
    DEnt e[4] = {{".", 1, NULL, 0}, {"key_input.bcwav", 0, a, 5}, {"very_long_name_beyond_buffer.bcwav", 0, c, 3}, {"x", 0, c, 0}};
    size_t len;
    uint8_t *f = build_darc(e, 4, &len);
    uint32_t idx = 0;
    char name[8];
    const uint8_t *d;
    size_t ds;
    CHECK_EQ(darc_next(f, len, &idx, name, sizeof name, &d, &ds), 1);
    CHECK(!strcmp(name, "key_inp"));   /* truncated to 7 chars */
    CHECK_EQ(ds, 5);
    CHECK(!memcmp(d, "abcd", 5));
    char big[64];
    CHECK_EQ(darc_next(f, len, &idx, big, sizeof big, &d, &ds), 1);
    CHECK(!strcmp(big, "very_long_name_beyond_buffer.bcwav"));
    CHECK_EQ(ds, 3);
    CHECK_EQ(darc_next(f, len, &idx, big, sizeof big, &d, &ds), 1);
    CHECK(!strcmp(big, "x"));
    CHECK_EQ(ds, 0);
    CHECK_EQ(darc_next(f, len, &idx, big, sizeof big, &d, &ds), 0);
    int files;
    CHECK_EQ(darc_count(f, len, &files), 0);
    CHECK_EQ(files, 3);
    for (size_t l = 0; l < len; l++) darc_count(f, l, &files);   /* truncations: whatever the result, no overread */
    CHECK(darc_count(f, 0x10, &files) < 0);
    uint8_t *g = malloc(len);
#define MUT(stmt, expect) do { memcpy(g, f, len); stmt; CHECK_EQ(darc_count(g, len, &files), expect); } while (0)
    MUT(g[0] = 'D', BCWAV_E_MAGIC);
    MUT(w32(g + 0x10, 0xFFFFFFF0u), BCWAV_E_RANGE);              /* table offset */
    MUT(w32(g + 0x14, 0xFFFFFFF0u), BCWAV_E_RANGE);              /* table size */
    MUT(w32(g + 0x1C + 8, 0x7FFFFFFF), BCWAV_E_RANGE);           /* entry count */
    MUT(w32(g + 0x1C + 8, 0), BCWAV_E_RANGE);
    MUT(w32(g + 0x1C + 24 + 4, 0xFFFFFFF0u), BCWAV_E_RANGE);     /* file offset */
    MUT(w32(g + 0x1C + 24 + 8, 0xFFFFFFF0u), BCWAV_E_RANGE);     /* file size */
    MUT(w32(g + 0x1C + 24, 0x00FFFFFF), BCWAV_E_RANGE);          /* name offset */
    /* unterminated last name: overwrite the final NUL of the name table */
    MUT(w16(g + 0x1C + r32(g + 0x14) - 2, 'z'), BCWAV_E_RANGE);
#undef MUT
    free(g);
    int okc = 0, bad = 0;
    for (int t = 0; t < 4000; t++) {
        uint8_t *h = malloc(len);
        memcpy(h, f, len);
        for (int m = 0, nm = 1 + (int)(rnd() % 4); m < nm; m++) {
            size_t at = rnd() % len;
            if (rnd() & 1) h[at] = (uint8_t)rnd();
            else if (at + 4 <= len) w32(h + at, (rnd() & 1) ? rnd() : 0xFFFFFFF0u);
        }
        size_t l = (rnd() % 8 == 0) ? rnd() % (len + 1) : len;
        if (darc_count(h, l, &files) >= 0) okc++; else bad++;
        free(h);
    }
    printf("  darc mutations: %d listed, %d rejected\n", okc, bad);
    CHECK(darc_next(NULL, len, &idx, big, sizeof big, &d, &ds) == BCWAV_E_ARG);
    free(f);
}

int main(void) {
    test_pcm16();
    test_pcm8();
    test_ima_known();
    test_ima_random();
    test_dsp_known();
    test_dsp_random();
    test_rejects();
    test_mutations();
    test_darc();
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
