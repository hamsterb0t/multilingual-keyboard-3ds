/* Bounds-checked LZ11 / DARC / MSBT readers (see lfmt.h). */
#include "lfmt.h"
#include <stdlib.h>
#include <string.h>

uint8_t *lf_lz11(const uint8_t *src, uint32_t srcsz, uint32_t maxsz, uint32_t *outsz) {
    return lf_lz11_to(src, srcsz, maxsz, outsz, malloc, free);
}
/* same, the result in memory from get() */
uint8_t *lf_lz11_to(const uint8_t *src, uint32_t srcsz, uint32_t maxsz, uint32_t *outsz, void *(*get)(size_t), void (*put)(void *)) {
    if (!src || srcsz < 4 || src[0] != 0x11) return NULL;
    uint32_t size = src[1] | src[2] << 8 | src[3] << 16, i = 4;
    if (!size) {
        if (srcsz < 8) return NULL;
        size = lf_rd32(src + 4);
        i = 8;
    }
    if (!size || size > maxsz) return NULL;
    uint8_t *out = get(size);
    if (!out) return NULL;
    uint32_t o = 0;
    while (o < size) {
        if (i >= srcsz) goto bad;
        uint8_t flags = src[i++];
        for (int b = 0; b < 8 && o < size; b++) {
            if (!(flags & (0x80 >> b))) {
                if (i >= srcsz) goto bad;
                out[o++] = src[i++];
                continue;
            }
            if (i + 2 > srcsz) goto bad;
            uint8_t c = src[i];
            uint32_t len, disp;
            if ((c >> 4) == 0) {
                if (i + 3 > srcsz) goto bad;
                len = (((c & 0xF) << 4) | (src[i + 1] >> 4)) + 0x11;
                disp = (((src[i + 1] & 0xF) << 8) | src[i + 2]) + 1;
                i += 3;
            } else if ((c >> 4) == 1) {
                if (i + 4 > srcsz) goto bad;
                len = (((c & 0xF) << 12) | (src[i + 1] << 4) | (src[i + 2] >> 4)) + 0x111;
                disp = (((src[i + 2] & 0xF) << 8) | src[i + 3]) + 1;
                i += 4;
            } else {
                len = (c >> 4) + 1;
                disp = (((c & 0xF) << 8) | src[i + 1]) + 1;
                i += 2;
            }
            if (disp > o) goto bad;
            while (len-- && o < size) { out[o] = out[o - disp]; o++; }
        }
    }
    *outsz = size;
    return out;
bad:
    put(out);
    return NULL;
}

const uint8_t *lf_darc_get(const uint8_t *buf, uint32_t size, const char *name, uint32_t *outsz) {
    if (!buf || size < 0x1C || memcmp(buf, "darc", 4)) return NULL;
    uint32_t toff = lf_rd32(buf + 0x10);
    if (!lf_in(size, toff, 12)) return NULL;
    uint32_t n = lf_rd32(buf + toff + 8);              /* root entry: number of entries */
    if (n > (size - toff) / 12) return NULL;
    uint32_t noff = toff + n * 12;                     /* UTF-16 names follow the entries */
    for (uint32_t i = 1; i < n; i++) {
        const uint8_t *e = buf + toff + i * 12;
        uint32_t nm = lf_rd32(e);
        if (nm & 0x01000000) continue;                 /* directory */
        uint32_t s = noff + (nm & 0xFFFFFF);
        if (s < noff || s >= size) continue;
        size_t k = 0;
        for (;; k++) {
            if (!lf_in(size, s, (uint32_t)(2 * k + 2))) { k = (size_t)-1; break; }
            uint16_t ch = lf_rd16(buf + s + 2 * k);
            if (!name[k] || ch != (uint8_t)name[k]) break;
        }
        if (k == (size_t)-1 || name[k] || lf_rd16(buf + s + 2 * k)) continue;
        uint32_t off = lf_rd32(e + 4), len = lf_rd32(e + 8);
        if (!lf_in(size, off, len)) return NULL;
        if (outsz) *outsz = len;
        return buf + off;
    }
    return NULL;
}

/* section `magic` of an MSBT: data pointer and size, NULL if missing / out of range */
static const uint8_t *msbt_sec(const uint8_t *buf, uint32_t size, const char *magic, uint32_t *sz) {
    uint32_t o = 0x20;
    while (lf_in(size, o, 16)) {
        uint32_t s = lf_rd32(buf + o + 4);
        if (!lf_in(size, o + 16, s)) return NULL;
        if (!memcmp(buf + o, magic, 4)) { *sz = s; return buf + o + 16; }
        uint32_t next = (o + 16 + s + 15) & ~15u;
        if (next <= o) return NULL;
        o = next;
    }
    return NULL;
}

const uint16_t *lf_msbt_get(const uint8_t *buf, uint32_t size, const char *label, uint32_t *len) {
    if (!buf || size < 0x20 || memcmp(buf, "MsgStdBn", 8)) return NULL;
    if (buf[0x08] != 0xFF || buf[0x09] != 0xFE || buf[0x0C] != 1) return NULL;   /* little-endian BOM, UTF-16 text only */
    uint32_t lsz, tsz;
    const uint8_t *lbl = msbt_sec(buf, size, "LBL1", &lsz), *txt = msbt_sec(buf, size, "TXT2", &tsz);
    if (!lbl || !txt || lsz < 4 || tsz < 4) return NULL;
    uint32_t ng = lf_rd32(lbl), ll = (uint32_t)strlen(label), nstr = lf_rd32(txt);
    if (ng > (lsz - 4) / 8 || nstr > (tsz - 4) / 4) return NULL;
    for (uint32_t g = 0; g < ng; g++) {
        uint32_t cnt = lf_rd32(lbl + 4 + g * 8), p = lf_rd32(lbl + 8 + g * 8);
        for (uint32_t k = 0; k < cnt; k++) {
            if (!lf_in(lsz, p, 1)) break;
            uint32_t l = lbl[p];
            if (!lf_in(lsz, p + 1, l + 4)) break;
            if (l == ll && !memcmp(lbl + p + 1, label, l)) {
                uint32_t idx = lf_rd32(lbl + p + 1 + l);
                if (idx >= nstr) return NULL;
                uint32_t so = lf_rd32(txt + 4 + idx * 4);
                if (so < 4 + nstr * 4 || !lf_in(tsz, so, 2) || (so & 1)) return NULL;
                const uint16_t *s = (const uint16_t *)(txt + so);
                uint32_t n = 0, room = (tsz - so) / 2;
                while (n < room && s[n] && s[n] != 0x0E) n++;
                if (len) *len = n;
                return s;
            }
            p += 1 + l + 4;
        }
    }
    return NULL;
}
