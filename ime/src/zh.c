/* Chinese input front ends: 拼音 (pinyin), 注音 (zhuyin / bopomofo), 倉頡 (Cangjie), 速成 (Quick).
 * They only build the reading; ime_candidates() looks it up in the attached
 * dictionaries (scripts/dict/build_dicts.py).
 */
#include "ime.h"
#include "ime_internal.h"

/* Cangjie radicals for a..z (z = 重/collision key, unused by the tables) */
static const uint16_t RADICAL[26] = {
    0x65E5, 0x6708, 0x91D1, 0x6728, 0x6C34, 0x706B, 0x571F, 0x7AF9, 0x6208, 0x5341, 0x5927, 0x4E2D, 0x4E00,
    0x5F13, 0x4EBA, 0x5FC3, 0x624B, 0x53E3, 0x5C38, 0x5EFF, 0x5C71, 0x5973, 0x7530, 0x96E3, 0x535C, 0x91CD,
};

/* Daqian (大千) standard bopomofo keyboard on ASCII keys */
static const struct { char k; uint16_t z; } DAQIAN[] = {
    {'1', 0x3105}, {'q', 0x3106}, {'a', 0x3107}, {'z', 0x3108}, {'2', 0x3109}, {'w', 0x310A},
    {'s', 0x310B}, {'x', 0x310C}, {'e', 0x310D}, {'d', 0x310E}, {'c', 0x310F}, {'r', 0x3110},
    {'f', 0x3111}, {'v', 0x3112}, {'5', 0x3113}, {'t', 0x3114}, {'g', 0x3115}, {'b', 0x3116},
    {'y', 0x3117}, {'h', 0x3118}, {'n', 0x3119}, {'u', 0x3127}, {'j', 0x3128}, {'m', 0x3129},
    {'8', 0x311A}, {'i', 0x311B}, {'k', 0x311C}, {',', 0x311D}, {'9', 0x311E}, {'o', 0x311F},
    {'l', 0x3120}, {'.', 0x3121}, {'0', 0x3122}, {'p', 0x3123}, {';', 0x3124}, {'/', 0x3125},
    {'-', 0x3126}, {'6', 0x02CA}, {'3', 0x02C7}, {'4', 0x02CB}, {'7', 0x02D9},
};

static int is_tone(uint32_t k) { return k == 0x02C9 || k == 0x02CA || k == 0x02C7 || k == 0x02CB || k == 0x02D9; }
static int is_bopomofo(uint32_t k) { return k >= 0x3105 && k <= 0x3129; }

static ime_result push(ime_ctx *c, uint16_t ch) {
    uint8_t before = c->commit_len;
    reading_push(c, ch);
    return c->commit_len != before ? IME_COMMITTED : IME_OK;
}

ime_result zh_key(ime_ctx *c, uint32_t key) {
    uint32_t low = (key >= 'A' && key <= 'Z') ? key + ('a' - 'A') : key;
    switch (c->mode) {
    case IME_ZH_PINYIN:
        if (low >= 'a' && low <= 'z') return push(c, (uint16_t)low);
        if (key == '\'' && c->reading_len)             /* syllable separator, never doubled */
            return c->reading[c->reading_len - 1] != '\'' ? push(c, '\'') : IME_IGNORED;
        break;
    case IME_ZH_ZHUYIN: {
        uint32_t z = key;
        for (unsigned i = 0; i < sizeof(DAQIAN) / sizeof(DAQIAN[0]); i++)
            if ((uint32_t)(unsigned char)DAQIAN[i].k == low) { z = DAQIAN[i].z; break; }
        if (is_bopomofo(z)) return push(c, (uint16_t)z);
        if (is_tone(z)) {                              /* one tone mark after a syllable */
            if (c->reading_len && !is_tone(c->reading[c->reading_len - 1])) return push(c, (uint16_t)z);
            return IME_IGNORED;
        }
        break;
    }
    default: {                                         /* Cangjie / Quick */
        uint32_t k = low;
        for (int i = 0; i < 25; i++)
            if (key == RADICAL[i]) k = 'a' + (uint32_t)i;
        if (k >= 'a' && k <= 'y') {
            unsigned max = c->mode == IME_ZH_QUICK ? 2 : 5;
            if (c->reading_len >= max) return IME_IGNORED;
            return push(c, (uint16_t)k);
        }
        break;
    }
    }
    return reading_pass_key(c, key);
}

size_t zh_preedit(const ime_ctx *c, uint16_t *out, size_t cap) {
    size_t n = 0;
    for (; n < c->reading_len && n < cap; n++) {
        uint16_t ch = c->reading[n];
        if ((c->mode == IME_ZH_CANGJIE || c->mode == IME_ZH_QUICK) && ch >= 'a' && ch <= 'z') ch = RADICAL[ch - 'a'];
        out[n] = ch;
    }
    return n;
}

/* Dictionary key for the reading: separators/tones dropped.  map[j] = reading
 * index where key symbol j starts, map[n] = reading length (so a prefix of j
 * symbols consumes map[j] reading units, separators included). */
size_t zh_lookup_key(const ime_ctx *c, uint16_t *key, uint8_t *map, size_t cap) {
    size_t n = 0;
    for (uint8_t i = 0; i < c->reading_len && n < cap; i++) {
        uint16_t ch = c->reading[i];
        if (ch == '\'' || is_tone(ch)) continue;
        map[n] = i;
        key[n++] = ch;
    }
    map[n] = c->reading_len;
    return n;
}
