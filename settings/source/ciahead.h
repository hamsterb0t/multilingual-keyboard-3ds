/* What fontget.c knows of the four system fonts on Nintendo's update server, and the first part of a CIA file made of the
 * server's ticket (cetk) and title list (tmd). Plain C, no libctru: also built by tests/host_cur. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* in the order of XF_* (xfont.h). size: of the only content; sha: SHA-256 of tmd.<version> */
typedef struct { uint64_t tid; uint16_t version; uint32_t size; uint8_t sha[32]; } FontTitle;
static const FontTitle FONT_TITLE[4] = {
    {0x0004009B00014002ULL, 0, 1466880, {0x9e, 0x43, 0x87, 0x98, 0x20, 0x33, 0x8e, 0xae, 0x39, 0x3f, 0xa6, 0x23, 0x1d, 0x33, 0xac, 0x8d,
        0xdd, 0xfe, 0xfd, 0x85, 0x7c, 0xb0, 0xf8, 0x0a, 0x20, 0x0a, 0x9c, 0xd4, 0x0e, 0x6e, 0xf9, 0x30}},
    {0x0004009B00014102ULL, 1024, 1540608, {0x9b, 0x7c, 0x6b, 0x18, 0xce, 0x58, 0x4f, 0xc0, 0x30, 0xe5, 0x2d, 0xce, 0xb1, 0x63, 0x2f, 0xcc,
        0xa6, 0x03, 0x6b, 0x18, 0xe9, 0x32, 0x39, 0xee, 0xcd, 0x42, 0xc8, 0xcb, 0x32, 0x4c, 0x73, 0x4e}},
    {0x0004009B00014202ULL, 1024, 545280, {0x02, 0x47, 0x22, 0x39, 0x2f, 0x74, 0x72, 0xe1, 0xde, 0x9f, 0x00, 0xe9, 0xfc, 0x6a, 0xff, 0x12,
        0xc4, 0xdb, 0x8a, 0x10, 0x62, 0xc6, 0x7e, 0x26, 0x95, 0xc6, 0xd8, 0xef, 0x9c, 0x45, 0x8e, 0x01}},
    {0x0004009B00014302ULL, 1024, 1856000, {0xe8, 0x0c, 0x51, 0x55, 0xe1, 0x05, 0xdc, 0x09, 0x7b, 0xcb, 0x68, 0x20, 0x54, 0x17, 0xea, 0x31,
        0xa1, 0x70, 0x4f, 0xd2, 0x79, 0x25, 0x2d, 0xff, 0x03, 0xe8, 0x09, 0xfc, 0xa1, 0xf8, 0xe9, 0x54}},
};

/* The Korean one again, for putting it back over another font: SHA-256 of its ticket, of its content as the server sends it, and the
 * start of that of the font inside, unpacked */
static const uint8_t KR_TICKET_SHA[32] = {0xd2, 0x2b, 0xf1, 0xb3, 0x32, 0x48, 0x0c, 0xc9, 0xc8, 0x6e, 0x74, 0xbf, 0xe9, 0x40, 0x65, 0xe7,
    0xf5, 0xe2, 0x83, 0xf0, 0xdb, 0xe4, 0x13, 0xb9, 0xb9, 0x65, 0x75, 0xbd, 0x9d, 0xc4, 0x59, 0xbe};
static const uint8_t KR_CONTENT_SHA[32] = {0x8b, 0xf8, 0x11, 0xaa, 0x0a, 0xc9, 0x34, 0x9b, 0xb2, 0x64, 0x8f, 0x22, 0x6e, 0xa4, 0x65, 0x71,
    0x94, 0xdd, 0xdb, 0x19, 0xce, 0xf6, 0x48, 0xb0, 0xa0, 0xab, 0x71, 0xd0, 0xd6, 0x35, 0x00, 0x13};
static const uint8_t KR_FONT_SHA[4] = {0x8e, 0x45, 0xf1, 0x95};
#define KR_FONT_SIZE 1400192u

static inline uint32_t ch_b32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static inline uint64_t ch_b64(const uint8_t *p) { return (uint64_t)ch_b32(p) << 32 | ch_b32(p + 4); }
static inline void ch_w32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> 8 * i); }

/* ---- SHA-256 */
static inline uint32_t ch_ror(uint32_t x, int n) { return x >> n | x << (32 - n); }
static inline void ch_block(uint32_t *h, const uint8_t *p) {
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74,
        0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d,
        0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e,
        0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
        0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t w[64], s[8];
    for (int i = 0; i < 16; i++) w[i] = ch_b32(p + 4 * i);
    for (int i = 16; i < 64; i++)
        w[i] = w[i - 16] + (ch_ror(w[i - 15], 7) ^ ch_ror(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (ch_ror(w[i - 2], 17) ^ ch_ror(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(s, h, sizeof s);
    for (int i = 0; i < 64; i++) {
        uint32_t a = s[7] + (ch_ror(s[4], 6) ^ ch_ror(s[4], 11) ^ ch_ror(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[i] + w[i];
        uint32_t b = (ch_ror(s[0], 2) ^ ch_ror(s[0], 13) ^ ch_ror(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        memmove(s + 1, s, 28);
        s[4] += a, s[0] = a + b;
    }
    for (int i = 0; i < 8; i++) h[i] += s[i];
}
static inline void ch_sha256(const uint8_t *d, size_t n, uint8_t out[32]) {
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint8_t t[128] = {0};
    size_t i = 0;
    for (; i + 64 <= n; i += 64) ch_block(h, d + i);
    size_t r = n - i, end = r < 56 ? 64 : 128;
    if (r) memcpy(t, d + i, r);
    t[r] = 0x80;
    for (int k = 0; k < 8; k++) t[end - 1 - (size_t)k] = (uint8_t)((uint64_t)n * 8 >> 8 * k);
    ch_block(h, t);
    if (end == 128) ch_block(h, t + 64);
    for (int k = 0; k < 32; k++) out[k] = (uint8_t)(h[k / 4] >> (24 - 8 * (k % 4)));
}

/* ---- LZ11, whole. NULL = no such file, or no memory */
static inline uint8_t *ch_lz11(const uint8_t *d, size_t n, size_t *size) {
    if (n < 4 || d[0] != 0x11) return NULL;
    size_t m = d[1] | d[2] << 8 | d[3] << 16, p = 4, o = 0;
    if (!m) { if (n < 8) return NULL; m = (d[4] | d[5] << 8 | d[6] << 16 | (size_t)d[7] << 24), p = 8; }
    if (!m || m > 0x2000000) return NULL;
    uint8_t *b = malloc(m);
    if (!b) return NULL;
    while (o < m) {
        if (p >= n) goto bad;
        int f = d[p++];
        for (int i = 0; i < 8 && o < m; i++, f <<= 1) {
            if (p >= n) goto bad;
            if (!(f & 0x80)) { b[o++] = d[p++]; continue; }
            if (n - p < 4 && n - p < (d[p] >> 4 == 0 ? 3u : d[p] >> 4 == 1 ? 4u : 2u)) goto bad;
            size_t t = d[p] >> 4, len, dist;
            if (t == 0) len = ((d[p] & 15) << 4 | d[p + 1] >> 4) + 0x11, dist = (d[p + 1] & 15) << 8 | d[p + 2], p += 3;
            else if (t == 1) len = ((d[p] & 15) << 12 | d[p + 1] << 4 | d[p + 2] >> 4) + 0x111, dist = (d[p + 2] & 15) << 8 | d[p + 3], p += 4;
            else len = t + 1, dist = (d[p] & 15) << 8 | d[p + 1], p += 2;
            if (dist >= o || len > m - o) goto bad;
            while (len--) b[o] = b[o - dist - 1], o++;
        }
    }
    *size = m;
    return b;
bad:
    free(b);
    return NULL;
}

/* ---- CIA: header, certificates (CA, XS, CP), ticket, title list; the content follows.
 * tmd and cetk start with a RSA-2048 signature (0x140 bytes) and end with two certificates: CP or XS (0x300), CA (0x400). */
#define CH_TMD 0xB34u      /* a title list of one content */
#define CH_CERTS 0x700u
#define CIA_HEAD 0x3900u   /* 0x2DC0 + CH_TMD, rounded up to 0x40 */
/* false = not the two files expected for this title. *id: the name of the content on the server */
static inline bool cia_head(uint8_t out[CIA_HEAD], const uint8_t *tmd, size_t ntmd, const uint8_t *cetk, size_t ncetk, const FontTitle *t, uint32_t *id) {
    if (ntmd != CH_TMD + CH_CERTS || ncetk != 0x350 + CH_CERTS || ch_b32(tmd) != 0x10004 || ch_b32(cetk) != 0x10004) return false;
    if (ch_b64(tmd + 0x18C) != t->tid || ch_b64(cetk + 0x1DC) != t->tid || (tmd[0x1DC] << 8 | tmd[0x1DD]) != t->version) return false;
    const uint8_t *c = tmd + 0xB04;
    if ((tmd[0x1DE] << 8 | tmd[0x1DF]) != 1 || (c[4] << 8 | c[5]) != 0 || ch_b64(c + 8) != t->size) return false;
    memset(out, 0, CIA_HEAD);
    ch_w32(out, 0x2020), ch_w32(out + 8, 0xA00), ch_w32(out + 12, 0x350), ch_w32(out + 16, CH_TMD), ch_w32(out + 24, t->size);
    out[32] = 0x80;   /* content 0 is there */
    memcpy(out + 0x2040, cetk + 0x650, 0x400), memcpy(out + 0x2440, cetk + 0x350, 0x300), memcpy(out + 0x2740, tmd + CH_TMD, 0x300);
    memcpy(out + 0x2A40, cetk, 0x350);
    memcpy(out + 0x2DC0, tmd, CH_TMD);
    *id = ch_b32(c);
    return true;
}
