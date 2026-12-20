/* Dubeolsik (2-set) Hangul composer.
 *
 * Input keys are Unicode compatibility jamo (U+3131..U+3163) as produced by a
 * dubeolsik key layout. Output is UTF-16. No allocation; all state lives in
 * ime_ctx so it can sit in an applet's static memory.
 */
#include "ime.h"
#include "ime_internal.h"

/* compatibility jamo U+3131.. → choseong index (-1 = cannot start a syllable) */
static const int8_t CHO_OF[30] = {
    /* ㄱ ㄲ ㄳ ㄴ ㄵ ㄶ ㄷ ㄸ ㄹ ㄺ */  0, 1, -1, 2, -1, -1, 3, 4, 5, -1,
    /* ㄻ ㄼ ㄽ ㄾ ㄿ ㅀ ㅁ ㅂ ㅃ ㅄ */ -1, -1, -1, -1, -1, -1, 6, 7, 8, -1,
    /* ㅅ ㅆ ㅇ ㅈ ㅉ ㅊ ㅋ ㅌ ㅍ ㅎ */  9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
};
/* compatibility jamo → jongseong index (0 = cannot be a final) */
static const int8_t JONG_OF[30] = {
    /* ㄱ ㄲ ㄳ ㄴ ㄵ ㄶ ㄷ ㄸ ㄹ ㄺ */  1, 2, 3, 4, 5, 6, 7, 0, 8, 9,
    /* ㄻ ㄼ ㄽ ㄾ ㄿ ㅀ ㅁ ㅂ ㅃ ㅄ */ 10, 11, 12, 13, 14, 15, 16, 17, 0, 18,
    /* ㅅ ㅆ ㅇ ㅈ ㅉ ㅊ ㅋ ㅌ ㅍ ㅎ */ 19, 20, 21, 22, 0, 23, 24, 25, 26, 27,
};
static const uint16_t CHO_JAMO[19] = {
    0x3131, 0x3132, 0x3134, 0x3137, 0x3138, 0x3139, 0x3141, 0x3142, 0x3143, 0x3145,
    0x3146, 0x3147, 0x3148, 0x3149, 0x314A, 0x314B, 0x314C, 0x314D, 0x314E,
};
static const uint16_t JONG_JAMO[28] = {
    0,      0x3131, 0x3132, 0x3133, 0x3134, 0x3135, 0x3136, 0x3137, 0x3139, 0x313A,
    0x313B, 0x313C, 0x313D, 0x313E, 0x313F, 0x3140, 0x3141, 0x3142, 0x3144, 0x3145,
    0x3146, 0x3147, 0x3148, 0x314A, 0x314B, 0x314C, 0x314D, 0x314E,
};

/* compound finals: (first jong, added consonant jong) -> compound jong, and its split */
typedef struct { int8_t a, b, ab; } pair_t;
static const pair_t JONG_PAIRS[] = {
    {1, 19, 3},   /* ㄱ+ㅅ=ㄳ */
    {4, 22, 5},   /* ㄴ+ㅈ=ㄵ */
    {4, 27, 6},   /* ㄴ+ㅎ=ㄶ */
    {8, 1, 9},    /* ㄹ+ㄱ=ㄺ */
    {8, 16, 10},  /* ㄹ+ㅁ=ㄻ */
    {8, 17, 11},  /* ㄹ+ㅂ=ㄼ */
    {8, 19, 12},  /* ㄹ+ㅅ=ㄽ */
    {8, 25, 13},  /* ㄹ+ㅌ=ㄾ */
    {8, 26, 14},  /* ㄹ+ㅍ=ㄿ */
    {8, 27, 15},  /* ㄹ+ㅎ=ㅀ */
    {17, 19, 18}, /* ㅂ+ㅅ=ㅄ */
};
/* compound medials (jung indexes) */
static const pair_t JUNG_PAIRS[] = {
    {8, 0, 9},    /* ㅗ+ㅏ=ㅘ */
    {8, 1, 10},   /* ㅗ+ㅐ=ㅙ */
    {8, 20, 11},  /* ㅗ+ㅣ=ㅚ */
    {13, 4, 14},  /* ㅜ+ㅓ=ㅝ */
    {13, 5, 15},  /* ㅜ+ㅔ=ㅞ */
    {13, 20, 16}, /* ㅜ+ㅣ=ㅟ */
    {18, 20, 19}, /* ㅡ+ㅣ=ㅢ */
};

#define N(arr) (int)(sizeof(arr) / sizeof((arr)[0]))

static int8_t combine(const pair_t *t, int n, int8_t a, int8_t b) {
    for (int i = 0; i < n; i++)
        if (t[i].a == a && t[i].b == b) return t[i].ab;
    return -1;
}
static int split_jong(int8_t ab, int8_t *a, int8_t *b) {
    for (int i = 0; i < N(JONG_PAIRS); i++)
        if (JONG_PAIRS[i].ab == ab) { *a = JONG_PAIRS[i].a; *b = JONG_PAIRS[i].b; return 1; }
    return 0;
}
/* jongseong index → choseong index of the same consonant */
static int8_t jong_to_cho(int8_t jong) {
    uint16_t cp = JONG_JAMO[jong];
    return CHO_OF[cp - 0x3131];
}

static int is_consonant(uint32_t k) { return k >= 0x3131 && k <= 0x314E; }
static int is_vowel(uint32_t k) { return k >= 0x314F && k <= 0x3163; }

uint16_t hangul_current(const ime_ctx *c) {
    if (c->cho >= 0 && c->jung >= 0)
        return (uint16_t)(0xAC00 + (c->cho * 21 + c->jung) * 28 + (c->jong > 0 ? c->jong : 0));
    if (c->cho >= 0) return CHO_JAMO[c->cho];
    if (c->jung >= 0) return (uint16_t)(0x314F + c->jung);
    return 0;
}

static int composing(const ime_ctx *c) { return c->cho >= 0 || c->jung >= 0; }

static void push_history(ime_ctx *c) {
    if (c->history_len < IME_HISTORY_MAX) {
        c->history[c->history_len][0] = c->cho;
        c->history[c->history_len][1] = c->jung;
        c->history[c->history_len][2] = c->jong;
        c->history_len++;
    }
}

static ime_result commit_current(ime_ctx *c) {
    ime_result r = IME_OK;
    if (composing(c)) r = ime_internal_commit_char(c, hangul_current(c));
    c->cho = c->jung = -1;
    c->jong = 0;
    c->history_len = 0;
    return r;
}

ime_result hangul_key(ime_ctx *c, uint32_t key) {
    if (is_consonant(key)) {
        int8_t cho = CHO_OF[key - 0x3131];
        int8_t jong = JONG_OF[key - 0x3131];
        if (c->cho >= 0 && c->jung >= 0) {
            if (c->jong == 0 && jong > 0) {            /* 가 + ㄱ = 각 */
                push_history(c);
                c->jong = jong;
                return IME_OK;
            }
            if (c->jong > 0 && jong > 0) {             /* 갈 + ㄱ = 갉 */
                int8_t ab = combine(JONG_PAIRS, N(JONG_PAIRS), c->jong, jong);
                if (ab >= 0) {
                    push_history(c);
                    c->jong = ab;
                    return IME_OK;
                }
            }
        }
        /* start a new syllable with this consonant */
        ime_result r = commit_current(c);
        if (cho < 0) {                                  /* compound-only jamo typed directly */
            ime_result r2 = ime_internal_commit_char(c, (uint16_t)key);
            return r2 == IME_FULL ? r2 : IME_COMMITTED;
        }
        push_history(c);
        c->cho = cho;
        return r == IME_FULL ? r : (c->commit_len ? IME_COMMITTED : IME_OK);
    }

    if (is_vowel(key)) {
        int8_t v = (int8_t)(key - 0x314F);
        if (c->jung >= 0 && c->jong == 0) {             /* ㅗ + ㅏ = ㅘ */
            int8_t ab = combine(JUNG_PAIRS, N(JUNG_PAIRS), c->jung, v);
            if (ab >= 0) {
                push_history(c);
                c->jung = ab;
                return IME_OK;
            }
        }
        if (c->cho >= 0 && c->jung < 0) {               /* ㄱ + ㅏ = 가 */
            push_history(c);
            c->jung = v;
            return IME_OK;
        }
        if (c->cho >= 0 && c->jung >= 0 && c->jong > 0) {
            /* the final moves to the next syllable: 각 + ㅏ = 가가, 갉 + ㅏ = 갈가 */
            int8_t a, b, move;
            if (split_jong(c->jong, &a, &b)) { c->jong = a; move = b; }
            else { move = c->jong; c->jong = 0; }
            ime_result r = commit_current(c);
            push_history(c);                            /* state "consonant only" */
            c->cho = jong_to_cho(move);
            push_history(c);
            c->jung = v;
            /* history = [empty-before-cho, cho] so backspace gives 가ㄱ → 가 */
            return r == IME_FULL ? r : IME_COMMITTED;
        }
        ime_result r = commit_current(c);               /* lone vowel */
        push_history(c);
        c->jung = v;
        return r == IME_FULL ? r : (c->commit_len ? IME_COMMITTED : IME_OK);
    }

    /* anything else: finish the syllable, then pass the key through */
    ime_result done = commit_current(c);
    if (key > 0xFFFF)   /* special keys (NEXT, 12-key pad, ...) are not characters */
        return done == IME_FULL ? IME_FULL : (c->commit_len ? IME_COMMITTED : IME_IGNORED);
    return ime_internal_commit_char(c, (uint16_t)key) == IME_FULL ? IME_FULL : IME_COMMITTED;
}

ime_result hangul_backspace(ime_ctx *c) {
    if (!composing(c)) return IME_IGNORED;              /* caller deletes committed text */
    if (c->history_len == 0) {
        c->cho = c->jung = -1;
        c->jong = 0;
        return IME_OK;
    }
    c->history_len--;
    c->cho = c->history[c->history_len][0];
    c->jung = c->history[c->history_len][1];
    c->jong = c->history[c->history_len][2];
    return IME_OK;
}

void hangul_flush(ime_ctx *c) { commit_current(c); }
