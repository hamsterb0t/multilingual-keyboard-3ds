/* UTF-8 <-> UTF-16 helpers shared by the applet and the demo (header-only, no libctru; tests/host covers them).
 * Invalid or truncated UTF-8 becomes U+FFFD and never reads past the terminating NUL; 4-byte sequences become
 * surrogate pairs, and surrogate pairs (lone surrogates: U+FFFD) are encoded back as 4-byte UTF-8. */
#pragma once
#include <stddef.h>
#include <stdint.h>

static inline int utf8_cont(unsigned char c) { return (c & 0xC0) == 0x80; }

/* NUL-terminated UTF-8 -> at most cap UTF-16 units (no terminator); returns the number of units written */
static inline size_t u8_to_u16(const char *s, uint16_t *out, size_t cap) {
    const unsigned char *p = (const unsigned char *)s;
    size_t n = 0;
    while (*p && n < cap) {
        uint32_t c = 0xFFFD;
        size_t k = 1;
        if (p[0] < 0x80) c = p[0];
        else if ((p[0] & 0xE0) == 0xC0 && utf8_cont(p[1])) {
            c = (uint32_t)(p[0] & 0x1F) << 6 | (p[1] & 0x3F);
            k = 2;
            if (c < 0x80) c = 0xFFFD;   /* overlong */
        } else if ((p[0] & 0xF0) == 0xE0 && utf8_cont(p[1]) && utf8_cont(p[2])) {
            c = (uint32_t)(p[0] & 0x0F) << 12 | (uint32_t)(p[1] & 0x3F) << 6 | (p[2] & 0x3F);
            k = 3;
            if (c < 0x800 || (c >= 0xD800 && c <= 0xDFFF)) c = 0xFFFD;
        } else if ((p[0] & 0xF8) == 0xF0 && utf8_cont(p[1]) && utf8_cont(p[2]) && utf8_cont(p[3])) {
            c = (uint32_t)(p[0] & 0x07) << 18 | (uint32_t)(p[1] & 0x3F) << 12 | (uint32_t)(p[2] & 0x3F) << 6 | (p[3] & 0x3F);
            k = 4;
            if (c < 0x10000 || c > 0x10FFFF) c = 0xFFFD;
        }
        if (c >= 0x10000) {
            if (cap - n < 2) break;     /* no room for the pair: stop rather than split it */
            c -= 0x10000;
            out[n++] = (uint16_t)(0xD800 | c >> 10);
            out[n++] = (uint16_t)(0xDC00 | (c & 0x3FF));
        } else out[n++] = (uint16_t)c;
        p += k;
    }
    return n;
}

/* editing: units of the character that ends at s[i] / starts at s[i] (2 for a surrogate pair, 0 at the ends) */
static inline size_t u16_before(const uint16_t *s, size_t i) {
    return i >= 2 && (s[i - 1] & 0xFC00) == 0xDC00 && (s[i - 2] & 0xFC00) == 0xD800 ? 2 : i ? 1 : 0;
}
static inline size_t u16_after(const uint16_t *s, size_t n, size_t i) {
    return i + 1 < n && (s[i] & 0xFC00) == 0xD800 && (s[i + 1] & 0xFC00) == 0xDC00 ? 2 : i < n ? 1 : 0;
}
/* how many of the n units of s fit into room without cutting a surrogate pair */
static inline size_t u16_fit(const uint16_t *s, size_t n, size_t room) {
    if (n <= room) return n;
    return room && u16_after(s, n, room - 1) == 2 ? room - 1 : room;
}

/* n UTF-16 units -> NUL-terminated UTF-8 in out[cap]; stops before a character that would not fit; returns bytes */
static inline size_t u16_to_u8(const uint16_t *s, size_t n, char *out, size_t cap) {
    size_t o = 0;
    if (!cap) return 0;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = s[i];
        if (c >= 0xD800 && c <= 0xDBFF && i + 1 < n && s[i + 1] >= 0xDC00 && s[i + 1] <= 0xDFFF) {
            c = 0x10000 + ((c - 0xD800) << 10) + (s[i + 1] - 0xDC00);
            if (o + 4 >= cap) break;
            i++;
        } else if (c >= 0xD800 && c <= 0xDFFF) c = 0xFFFD;
        size_t need = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
        if (o + need >= cap) break;
        if (need == 1) out[o++] = (char)c;
        else if (need == 2) { out[o++] = (char)(0xC0 | c >> 6); out[o++] = (char)(0x80 | (c & 0x3F)); }
        else if (need == 3) {
            out[o++] = (char)(0xE0 | c >> 12); out[o++] = (char)(0x80 | ((c >> 6) & 0x3F)); out[o++] = (char)(0x80 | (c & 0x3F));
        } else {
            out[o++] = (char)(0xF0 | c >> 18); out[o++] = (char)(0x80 | ((c >> 12) & 0x3F));
            out[o++] = (char)(0x80 | ((c >> 6) & 0x3F)); out[o++] = (char)(0x80 | (c & 0x3F));
        }
    }
    out[o] = 0;
    return o;
}
