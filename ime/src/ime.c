#include <string.h>
#include "ime.h"
#include "ime_internal.h"

void ime_init(ime_ctx *c, ime_mode mode) {
    memset(c, 0, sizeof(*c));
    c->mode = mode;
    c->cho = c->jung = -1;
    c->jong = 0;
}

ime_result ime_internal_commit_char(ime_ctx *c, uint16_t ch) {
    if (c->sink_reading) return reading_push(c, ch);
    if (c->commit_len >= IME_COMMIT_MAX) { c->commit_lost = 1; return IME_FULL; }
    c->commit[c->commit_len++] = ch;
    return IME_COMMITTED;
}

static int keypad_mode(ime_mode m) {
    return m == IME_HANGUL_CHEONJIIN;
}

void ime_internal_flush(ime_ctx *c) {
    switch (c->mode) {
    case IME_HANGUL_2BEOL: hangul_flush(c); break;
    case IME_ROMAJI_HIRAGANA:
    case IME_ROMAJI_KATAKANA: kana_flush(c); break;
    case IME_JA_ROMAJI:
        c->sink_reading = 1;
        kana_flush(c);
        c->sink_reading = 0;
        reading_commit_raw(c);
        break;
    case IME_LATIN_DEADKEY: dead_flush(c); break;
    default:
        if (keypad_mode(c->mode)) kp_flush(c);
        else if (reading_mode(c->mode)) reading_commit_raw(c);
        break;
    }
}

/* IME_FULL 계약(ime_key와 같음): 조합 중인 것이 확정 버퍼에 다 들어가지 않으면
 * 부르기 전 상태 그대로 두고 FULL을 돌려준다. ime_take_commit 후 다시 부르면 된다.
 * 버퍼가 비어 있는데도 넘치는 경우(일본어 로마자: 읽기 32 + 남은 로마자)는 읽기 앞부분을
 * 들어가는 만큼 확정하고 나머지는 조합 중으로 남긴 채 FULL(꺼낸 뒤 다시 부르면 나머지 확정). */
ime_result ime_flush(ime_ctx *c) {
    uint8_t before = c->commit_len;
    ime_ctx saved = *c;
    c->commit_lost = 0;
    ime_internal_flush(c);
    if (!c->commit_lost) return c->commit_len != before ? IME_COMMITTED : IME_IGNORED;
    *c = saved;
    if (!before) {
        if (reading_mode(c->mode) && c->reading_len) reading_commit_fit(c);
        else ime_internal_flush(c);       /* not reachable with the current buffer sizes */
    }
    return IME_FULL;
}

/* 넘치면(FULL) 모드를 바꾸지 않는다: ime_take_commit 후 다시 부르면 된다. */
ime_result ime_set_mode(ime_ctx *c, ime_mode mode) {
    ime_result r = ime_flush(c);
    if (r == IME_FULL) return IME_FULL;
    uint16_t keep[IME_COMMIT_MAX];
    uint8_t n = c->commit_len;
    struct ime_dict *d0 = c->dict[0], *d1 = c->dict[1];
    memcpy(keep, c->commit, n * sizeof(uint16_t));
    ime_init(c, mode);
    memcpy(c->commit, keep, n * sizeof(uint16_t));
    c->commit_len = n;
    c->dict[0] = d0;
    c->dict[1] = d1;
    return r == IME_COMMITTED ? IME_COMMITTED : IME_OK;
}

/* JA romaji: letters and the kana punctuation keys go into the reading */
static ime_result ja_romaji_key(ime_ctx *c, uint32_t key) {
    uint32_t k = (key >= 'A' && key <= 'Z') ? key + ('a' - 'A') : key;
    int comp = (k >= 'a' && k <= 'z') || (k == '\'' && c->romaji_len > 0) ||
               k == '-' || k == ',' || k == '.' || k == '[' || k == ']';
    if (!comp) return reading_pass_key(c, key);
    uint8_t before = c->commit_len;
    c->sink_reading = 1;
    ime_result r = kana_key(c, k);
    c->sink_reading = 0;
    if (r == IME_FULL) return r;
    return c->commit_len != before ? IME_COMMITTED : IME_OK;
}

static ime_result key_dispatch(ime_ctx *c, uint32_t key) {
    switch (c->mode) {
    case IME_HANGUL_2BEOL: return hangul_key(c, key);
    case IME_ROMAJI_HIRAGANA:
    case IME_ROMAJI_KATAKANA: return kana_key(c, key);
    case IME_HANGUL_CHEONJIIN: return kp_key(c, key);
    case IME_JA_KANA: return jkana_key(c, key);
    case IME_JA_TOGGLE: return jtoggle_key(c, key);
    case IME_JA_ROMAJI: return ja_romaji_key(c, key);
    case IME_ZH_PINYIN:
    case IME_ZH_ZHUYIN:
    case IME_ZH_CANGJIE:
    case IME_ZH_QUICK: return zh_key(c, key);
    case IME_CYRILLIC_RU: return cyr_key(c, key);
    case IME_LATIN_DEADKEY: return dead_key(c, key);
    default:
        if (key > 0xFFFF) return IME_IGNORED; /* BMP only for now */
        return ime_internal_commit_char(c, (uint16_t)key);
    }
}

/* IME_FULL 계약("꺼내고 다시"): 확정 버퍼가 이미 차 있어 이 키의 확정이 넘치면
 * 키를 누르기 전 상태로 되돌리고 FULL을 돌려준다. 그래서 꺼낸 뒤 같은 키를 다시
 * 보내면 아무것도 사라지거나 두 번 들어가지 않는다. 버퍼가 비어 있을 때는 예전처럼
 * 처리한다(되돌리면 꺼낼 것 없이 FULL만 반복되므로). */
ime_result ime_key(ime_ctx *c, uint32_t key) {
    IME_GUARD_FULL(c, key_dispatch(c, key));
}

ime_result ime_backspace(ime_ctx *c) {
    switch (c->mode) {
    case IME_HANGUL_2BEOL: return hangul_backspace(c);
    case IME_ROMAJI_HIRAGANA:
    case IME_ROMAJI_KATAKANA: return kana_backspace(c);
    case IME_LATIN_DEADKEY:
        if (!c->dead) return IME_IGNORED;
        c->dead = 0;
        return IME_OK;
    case IME_JA_ROMAJI:
        if (c->romaji_len) return kana_backspace(c);
        /* fall through */
    default:
        if (keypad_mode(c->mode)) return kp_backspace(c);
        if (reading_mode(c->mode)) {
            c->tap_key = 0;
            if (!c->reading_len) return IME_IGNORED;
            c->reading_len--;
            return IME_OK;
        }
        return IME_IGNORED;
    }
}

static size_t copy_reading(const ime_ctx *c, uint16_t *out, size_t cap) {
    size_t n = c->reading_len < cap ? c->reading_len : cap;
    memcpy(out, c->reading, n * sizeof(uint16_t));
    return n;
}

size_t ime_preedit(const ime_ctx *c, uint16_t *out, size_t cap) {
    switch (c->mode) {
    case IME_HANGUL_2BEOL: {
        uint16_t ch = hangul_current(c);
        if (!ch || cap < 1) return 0;
        out[0] = ch;
        return 1;
    }
    case IME_ROMAJI_HIRAGANA:
    case IME_ROMAJI_KATAKANA: return kana_preedit(c, out, cap);
    case IME_JA_ROMAJI: {
        size_t n = copy_reading(c, out, cap);
        return n + kana_preedit(c, out + n, cap - n);
    }
    case IME_JA_KANA:
    case IME_JA_TOGGLE: return copy_reading(c, out, cap);
    case IME_ZH_PINYIN:
    case IME_ZH_ZHUYIN:
    case IME_ZH_CANGJIE:
    case IME_ZH_QUICK: return zh_preedit(c, out, cap);
    case IME_LATIN_DEADKEY:
        if (!c->dead || cap < 1) return 0;
        out[0] = c->dead;
        return 1;
    default:
        if (keypad_mode(c->mode)) return kp_preedit(c, out, cap);
        return 0;
    }
}

int ime_composing(const ime_ctx *c) {
    uint16_t tmp[IME_PREEDIT_MAX];
    return ime_preedit(c, tmp, IME_PREEDIT_MAX) > 0;
}

size_t ime_take_commit(ime_ctx *c, uint16_t *out, size_t cap) {
    size_t n = c->commit_len < cap ? c->commit_len : cap;
    memcpy(out, c->commit, n * sizeof(uint16_t));
    memmove(c->commit, c->commit + n, (c->commit_len - n) * sizeof(uint16_t));
    c->commit_len = (uint8_t)(c->commit_len - n);
    return n;
}
