/* Reading buffer and candidate conversion shared by the Japanese and Chinese
 * modes.  The reading is what the user typed (kana, pinyin letters, bopomofo,
 * cangjie codes); ime_candidates() looks it up in the attached dictionaries.
 */
#include <string.h>
#include "ime.h"
#include "ime_internal.h"

int reading_mode(ime_mode m) {
    return m == IME_JA_KANA || m == IME_JA_TOGGLE || m == IME_JA_ROMAJI || m == IME_ZH_PINYIN ||
           m == IME_ZH_ZHUYIN || m == IME_ZH_CANGJIE || m == IME_ZH_QUICK;
}

static ime_result commit_direct(ime_ctx *c, uint16_t ch) {
    uint8_t s = c->sink_reading;
    c->sink_reading = 0;
    ime_result r = ime_internal_commit_char(c, ch);
    c->sink_reading = s;
    return r;
}

void reading_commit_raw(ime_ctx *c) {
    for (uint8_t i = 0; i < c->reading_len; i++) commit_direct(c, c->reading[i]);
    c->reading_len = 0;
    c->tap_key = 0;
}

void reading_commit_fit(ime_ctx *c) {
    uint8_t n = c->reading_len, room = (uint8_t)(IME_COMMIT_MAX - c->commit_len);
    if (n > room) n = room;
    for (uint8_t i = 0; i < n; i++) commit_direct(c, c->reading[i]);
    memmove(c->reading, c->reading + n, (size_t)(c->reading_len - n) * sizeof(uint16_t));
    c->reading_len = (uint8_t)(c->reading_len - n);
    c->tap_key = 0;
}

ime_result reading_push(ime_ctx *c, uint16_t ch) {
    ime_result r = IME_OK;
    if (c->reading_len >= IME_READING_MAX) {   /* overflow: hand the text over unconverted */
        reading_commit_raw(c);
        r = IME_COMMITTED;
    }
    c->reading[c->reading_len++] = ch;
    return r;
}

ime_result reading_pass_key(ime_ctx *c, uint32_t key) {
    c->tap_key = 0;
    /* NEXT only ends a multi-tap (the UI may send it on a timer in every mode):
     * it must not push the reading out unconverted, as in 50音/ケータイ. */
    if (key == IME_KEY_NEXT) return IME_OK;
    if (!c->commit_len) {               /* ime_key does not guard an empty buffer: */
        ime_ctx saved = *c;             /* a long reading may still not fit in one go */
        c->commit_lost = 0;
        ime_internal_flush(c);
        if (c->commit_lost) {           /* commit what fits, keep the rest and the key */
            *c = saved;
            reading_commit_fit(c);
            return IME_FULL;
        }
    } else {
        ime_internal_flush(c);
    }
    if (key > 0xFFFF) return c->commit_len ? IME_COMMITTED : IME_IGNORED;
    return ime_internal_commit_char(c, (uint16_t)key);
}

void ime_attach_dict(ime_ctx *c, int slot, ime_dict *d) {
    if (slot >= 0 && slot < 2) c->dict[slot] = d;
}

/* ---- candidate list ---- */
/* A candidate longer than the commit buffer could never be committed whole
 * (ime_cand_select would cut it and lose the rest), so it is not listed. */
static int cand_add(ime_cand_list *l, const uint16_t *s, size_t n, size_t consume) {
    if (n == 0 || n > IME_COMMIT_MAX || consume > 255) return 0;
    for (uint16_t i = 0; i < l->count; i++)
        if (l->len[i] == n && memcmp(l->text + l->off[i], s, n * sizeof(uint16_t)) == 0) return 0;
    if (l->count >= IME_CAND_MAX || (size_t)l->text_len + n > IME_CAND_TEXT_MAX) return 0;
    l->off[l->count] = l->text_len;
    l->len[l->count] = (uint8_t)n;
    l->consume[l->count] = (uint8_t)consume;
    memcpy(l->text + l->text_len, s, n * sizeof(uint16_t));
    l->text_len = (uint16_t)(l->text_len + n);
    l->count++;
    return 1;
}

/* used by dict.c */
int ime_internal_cand_add(ime_cand_list *l, const uint16_t *s, size_t n, size_t consume) {
    return cand_add(l, s, n, consume);
}

static uint16_t to_hira(uint16_t ch) { return (ch >= 0x30A1 && ch <= 0x30F6) ? (uint16_t)(ch - 0x60) : ch; }
static uint16_t to_kata(uint16_t ch) { return (ch >= 0x3041 && ch <= 0x3096) ? (uint16_t)(ch + 0x60) : ch; }

static void ja_candidates(ime_ctx *c, ime_cand_list *l) {
    uint16_t key[IME_READING_MAX], tmp[IME_READING_MAX];
    size_t n = c->reading_len;
    for (size_t i = 0; i < n; i++) key[i] = to_hira(c->reading[i]);
    size_t top = n < IME_DICT_KEY_MAX ? n : IME_DICT_KEY_MAX;
    if (c->dict[0] && top == n) ime_dict_lookup(c->dict[0], key, n, (uint8_t)n, l);
    cand_add(l, key, n, n);                                  /* ひらがな */
    for (size_t i = 0; i < n; i++) tmp[i] = to_kata(key[i]);
    cand_add(l, tmp, n, n);                                  /* カタカナ */
    if (c->dict[0])
        for (size_t len = (top == n ? n - 1 : top); len >= 1; len--)
            ime_dict_lookup(c->dict[0], key, len, (uint8_t)len, l);
}

static void zh_candidates(ime_ctx *c, ime_cand_list *l) {
    uint16_t key[IME_READING_MAX];
    uint8_t map[IME_READING_MAX + 1];
    size_t n = zh_lookup_key(c, key, map, IME_READING_MAX);
    if (n == 0 || !c->dict[0]) return;
    if (c->mode == IME_ZH_CANGJIE || c->mode == IME_ZH_QUICK) {
        ime_dict_lookup(c->dict[0], key, n, c->reading_len, l);
        return;
    }
    size_t top = n < IME_DICT_KEY_MAX ? n : IME_DICT_KEY_MAX;
    if (top == n) {
        ime_dict_lookup(c->dict[0], key, n, c->reading_len, l);
        if (c->dict[1] && n >= 2) ime_dict_lookup(c->dict[1], key, n, c->reading_len, l);
    }
    for (size_t len = (top == n ? n - 1 : top); len >= 1; len--)
        ime_dict_lookup(c->dict[0], key, len, map[len], l);
}

size_t ime_candidates(ime_ctx *c, ime_cand_list *l) {
    l->count = 0;
    l->text_len = 0;
    if (c->mode == IME_JA_ROMAJI && c->romaji_len) {   /* trailing "n" → ん etc. */
        ime_ctx saved = *c;
        c->commit_lost = 0;
        c->sink_reading = 1;
        kana_flush(c);
        c->sink_reading = 0;
        /* The reading was already full: the flush pushed it out unconverted (and
         * lost text if the commit buffer had some).  Keep the romaji pending
         * instead and convert the reading as it is. */
        if (c->commit_len != saved.commit_len || c->commit_lost) *c = saved;
    }
    c->tap_key = 0;
    if (!c->reading_len) return 0;
    switch (c->mode) {
    case IME_JA_KANA:
    case IME_JA_TOGGLE:
    case IME_JA_ROMAJI: ja_candidates(c, l); break;
    case IME_ZH_PINYIN:
    case IME_ZH_ZHUYIN:
    case IME_ZH_CANGJIE:
    case IME_ZH_QUICK: zh_candidates(c, l); break;
    default: break;
    }
    return l->count;
}

size_t ime_cand_get(const ime_cand_list *l, size_t i, uint16_t *out, size_t cap) {
    if (i >= l->count) return 0;
    size_t n = l->len[i] < cap ? l->len[i] : cap;
    memcpy(out, l->text + l->off[i], n * sizeof(uint16_t));
    return n;
}

static ime_result cand_select(ime_ctx *c, const ime_cand_list *l, size_t i) {
    ime_result r = IME_COMMITTED;
    for (size_t k = 0; k < l->len[i]; k++)
        if (commit_direct(c, l->text[l->off[i] + k]) == IME_FULL) r = IME_FULL;
    size_t used = l->consume[i] < c->reading_len ? l->consume[i] : c->reading_len;
    memmove(c->reading, c->reading + used, (c->reading_len - used) * sizeof(uint16_t));
    c->reading_len = (uint8_t)(c->reading_len - used);
    c->tap_key = 0;
    return r;
}

ime_result ime_cand_select(ime_ctx *c, const ime_cand_list *l, size_t i) {
    if (i >= l->count) return IME_IGNORED;
    IME_GUARD_FULL(c, cand_select(c, l, i));   /* 넘치면 읽기를 지우지 않고 FULL */
}
