/* Binary dictionary reader (.imd, written by scripts/dict/imdict.py).
 *
 * Layout (little endian):
 *   0  "IMD1"   4 u16 version=1   6 u16 flags
 *   8  u32 nblocks   12 u32 index_off   16 u32 nentries   20 u8 alpha_n, 3 pad
 *   24 u16 alphabet[alpha_n]            (sorted; key symbol byte = position + 1)
 *   index_off: nblocks x 32 bytes { u32 offset, u16 length, u8 keylen, u8 key[25] }
 *              (the first key of every block)
 *   block (<= 4096 bytes): entries sorted by key bytes, front coded:
 *     u8 shared, u8 suffix_len, suffix bytes, u8 ncand, ncand x { u8 len, len x u16 }
 *
 * Only one block is cached (sizeof(ime_dict) ~ 4.7 KB); everything else stays
 * in the file and is read on demand, so a multi-megabyte dictionary on the SD
 * card costs no heap.
 */
#include <string.h>
#include "ime.h"
#include "ime_internal.h"

#define REC 32

static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static size_t mem_read(void *user, uint32_t off, void *buf, size_t len) {
    ime_dict *d = (ime_dict *)user;
    if (off >= d->mem_size) return 0;
    if (len > d->mem_size - off) len = d->mem_size - off;
    memcpy(buf, d->mem + off, len);
    return len;
}

static int dict_open(ime_dict *d, ime_dict_read_fn read, void *user, const uint8_t *mem, size_t mem_size) {
    uint8_t h[24];
    memset(d, 0, sizeof(*d));
    d->mem = mem;
    d->mem_size = mem_size;
    d->read = read;
    d->user = user;
    d->cached = -1;
    if (!read || read(user, 0, h, 24) != 24) return -1;
    if (memcmp(h, "IMD1", 4) != 0 || rd16(h + 4) != 1) return -2;
    d->flags = rd16(h + 6);
    d->nblocks = rd32(h + 8);
    d->index_off = rd32(h + 12);
    d->nentries = rd32(h + 16);
    d->alpha_n = h[20];
    uint8_t a[2 * 255];
    if (read(user, 24, a, 2u * d->alpha_n) != 2u * d->alpha_n) return -3;
    for (int i = 0; i < d->alpha_n; i++) d->alphabet[i] = rd16(a + 2 * i);
    if (!d->nblocks) return -4;
    /* a damaged block count must not wrap index_off + b * REC (the lookup would
     * read other bytes as index records), and the whole index must be in the file */
    if (d->nblocks > (0xFFFFFFFFu - d->index_off) / REC) return -5;
    uint8_t rec[REC];
    if (read(user, d->index_off + (d->nblocks - 1u) * REC, rec, REC) != REC) return -5;
    return 0;
}

int ime_dict_open(ime_dict *d, ime_dict_read_fn read, void *user) {
    return dict_open(d, read, user, NULL, 0);
}

int ime_dict_open_memory(ime_dict *d, const void *data, size_t size) {
    return dict_open(d, mem_read, d, (const uint8_t *)data, size);
}

/* code point → key byte (0 = not in alphabet) */
static uint8_t sym(const ime_dict *d, uint16_t ch) {
    int lo = 0, hi = d->alpha_n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (d->alphabet[mid] == ch) return (uint8_t)(mid + 1);
        if (d->alphabet[mid] < ch) lo = mid + 1; else hi = mid - 1;
    }
    return 0;
}

static int keycmp(const uint8_t *a, size_t an, const uint8_t *b, size_t bn) {
    size_t n = an < bn ? an : bn;
    int r = memcmp(a, b, n);
    if (r) return r;
    return an < bn ? -1 : an > bn ? 1 : 0;
}

static int read_rec(ime_dict *d, uint32_t b, uint8_t *rec) {
    return d->read(d->user, d->index_off + b * REC, rec, REC) == REC;
}

static int load_block(ime_dict *d, uint32_t b) {
    if (d->cached == (int32_t)b) return 1;
    uint8_t rec[REC];
    if (!read_rec(d, b, rec)) return 0;
    uint32_t off = rd32(rec);
    uint16_t len = rd16(rec + 4);
    if (len > IME_DICT_BLOCK_MAX || d->read(d->user, off, d->buf, len) != len) { d->cached = -1; return 0; }
    d->cached = (int32_t)b;
    d->cached_len = len;
    return 1;
}

size_t ime_dict_lookup(ime_dict *d, const uint16_t *key, size_t keylen, uint8_t consume, ime_cand_list *out) {
    uint8_t k[IME_DICT_KEY_MAX], rec[REC];
    if (!d || keylen == 0 || keylen > IME_DICT_KEY_MAX) return 0;
    for (size_t i = 0; i < keylen; i++)
        if (!(k[i] = sym(d, key[i]))) return 0;
    /* last block whose first key <= k */
    uint32_t lo = 0, hi = d->nblocks;          /* answer in [lo, hi) */
    while (hi - lo > 1) {
        uint32_t mid = lo + (hi - lo) / 2;
        if (!read_rec(d, mid, rec)) return 0;
        size_t rn = rec[6] > 25 ? 25 : rec[6];
        if (keycmp(rec + 7, rn, k, keylen) <= 0) lo = mid; else hi = mid;
    }
    if (!load_block(d, lo)) return 0;
    const uint8_t *p = d->buf, *end = d->buf + d->cached_len;
    uint8_t cur[256];
    size_t curn = 0, added = 0;
    uint16_t tmp[255];
    while (p + 2 <= end) {
        uint8_t shared = p[0], sl = p[1];
        p += 2;
        /* a damaged block must not write past cur (shared + sl can reach 510) */
        if (shared > curn || (size_t)shared + sl > sizeof cur || p + sl > end) break;
        memcpy(cur + shared, p, sl);
        curn = (size_t)shared + sl;
        p += sl;
        if (p >= end) break;
        uint8_t nc = *p++;
        int c = keycmp(cur, curn, k, keylen);
        for (uint8_t i = 0; i < nc; i++) {
            if (p >= end) return added;
            uint8_t n = *p++;
            if (p + 2u * n > end) return added;
            if (c == 0) {
                for (uint8_t j = 0; j < n; j++) tmp[j] = rd16(p + 2 * j);
                added += (size_t)ime_internal_cand_add(out, tmp, n, consume);
            }
            p += 2u * n;
        }
        if (c >= 0) break;                       /* sorted: passed the key */
    }
    return added;
}
