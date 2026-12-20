/* 12-key hangul: 천지인 (Cheonjiin), as on Samsung phones.  It is the only
 * 12-key layout (나랏글·스카이 and caller-defined tables were dropped).
 *
 * Keys edit a short sequence of jamo "elements" (multi-tap replaces the last
 * element, vowel strokes merge into it).  The sequence is replayed through the
 * dubeolsik composer (hangul.c) to get the text; syllables that the last
 * element can no longer change are committed and cut from the sequence.
 */
#include <string.h>
#include "ime.h"
#include "ime_internal.h"

#define ARAEA2 0x11A2u   /* internal: ㆍㆍ (shown as two ㆍ) */

/* compatibility jamo */
enum {
    G = 0x3131, GG = 0x3132, N_ = 0x3134, D = 0x3137, DD = 0x3138, R = 0x3139, M = 0x3141,
    B = 0x3142, BB = 0x3143, S = 0x3145, SS = 0x3146, NG = 0x3147, J = 0x3148, JJ = 0x3149,
    CH = 0x314A, K = 0x314B, T = 0x314C, P = 0x314D, H = 0x314E,
    A = 0x314F, AE = 0x3150, YA = 0x3151, YAE = 0x3152, EO = 0x3153, E = 0x3154, YEO = 0x3155,
    YE = 0x3156, O = 0x3157, WA = 0x3158, WAE = 0x3159, OE = 0x315A, YO = 0x315B, U = 0x315C,
    WEO = 0x315D, WE = 0x315E, WI = 0x315F, YU = 0x3160, EU = 0x3161, UI = 0x3162, I = 0x3163,
    AR = 0x318D
};

/* keys[0..9] = pad digits, [10] = *, [11] = #: multi-tap cycle, 0-terminated */
typedef struct { uint16_t keys[12][4]; } ime_keypad_layout;

static const ime_keypad_layout cheonjiin = {{
    {NG, M, 0},      /* 0: ㅇㅁ */
    {I, 0},          /* 1: ㅣ */
    {AR, 0},         /* 2: ㆍ */
    {EU, 0},         /* 3: ㅡ */
    {G, K, GG, 0},   /* 4: ㄱㅋ (ㄱ→ㅋ→ㄲ) */
    {N_, R, 0},      /* 5: ㄴㄹ */
    {D, T, DD, 0},   /* 6: ㄷㅌ (ㄷ→ㅌ→ㄸ) */
    {B, P, BB, 0},   /* 7: ㅂㅍ (ㅂ→ㅍ→ㅃ) */
    {S, H, SS, 0},   /* 8: ㅅㅎ (ㅅ→ㅎ→ㅆ) */
    {J, CH, JJ, 0},  /* 9: ㅈㅊ (ㅈ→ㅊ→ㅉ) */
    {0},             /* *: (caller) */
    {0},             /* #: (caller) */
}};

/* key-cap labels: the cycle without the double consonants */
static const uint16_t LABELS[12][3] = {
    {NG, M}, {I}, {AR}, {EU}, {G, K}, {N_, R}, {D, T}, {B, P}, {S, H}, {J, CH}, {0}, {0},
};

static const ime_keypad_layout *layout(const ime_ctx *c) {
    return c->mode == IME_HANGUL_CHEONJIIN ? &cheonjiin : NULL;
}

const uint16_t *ime_keypad_key_jamo(const ime_ctx *c, int k) {
    const ime_keypad_layout *l = layout(c);
    if (!l || k < 0 || k > 11) return NULL;
    return l->keys[k];
}

const uint16_t *ime_keypad_key_label(const ime_ctx *c, int k) {
    if (!layout(c) || k < 0 || k > 11) return NULL;
    return LABELS[k];
}

static int is_cons(uint16_t e) { return e >= 0x3131 && e <= 0x314E; }
static int is_vow(uint16_t e) { return e >= 0x314F && e <= 0x3163; }
static int is_araea(uint16_t e) { return e == AR || e == ARAEA2; }

/* double final consonants a touch UI may send as one jamo (ㄳ = ㄱ+ㅅ): the part
 * that moves to the next syllable when a vowel follows, 0 for any other jamo */
static uint16_t compound_tail(uint16_t e) {
    switch (e) {
    case 0x3133: case 0x313D: case 0x3144: return S;   /* ㄳ ㄽ ㅄ */
    case 0x3135: return J;                             /* ㄵ */
    case 0x3136: case 0x3140: return H;                /* ㄶ ㅀ */
    case 0x313A: return G;                             /* ㄺ */
    case 0x313B: return M;                             /* ㄻ */
    case 0x313C: return B;                             /* ㄼ */
    case 0x313E: return T;                             /* ㄾ */
    case 0x313F: return P;                             /* ㄿ */
    default: return 0;
    }
}

typedef struct { uint16_t a, b, r; } rule_t;
static const rule_t ARAEA_RULES[] = {
    {I, AR, A}, {A, AR, YA}, {EU, AR, U}, {U, AR, YU}, {AR, I, EO}, {ARAEA2, I, YEO},
    {AR, AR, ARAEA2}, {ARAEA2, AR, AR}, {AR, EU, O}, {ARAEA2, EU, YO}, {OE, AR, WA}, {YU, I, WEO},
};
static const rule_t VOWEL_RULES[] = {
    {A, I, AE}, {YA, I, YAE}, {EO, I, E}, {YEO, I, YE}, {O, I, OE}, {U, I, WI}, {WEO, I, WE},
    {EU, I, UI}, {WA, I, WAE}, {O, A, WA}, {U, EO, WEO}, {O, AE, WAE}, {U, E, WE},
};
#define NR(t) (sizeof(t) / sizeof((t)[0]))

static uint16_t rule(const rule_t *t, size_t n, uint16_t a, uint16_t b) {
    for (size_t i = 0; i < n; i++)
        if (t[i].a == a && t[i].b == b) return t[i].r;
    return 0;
}

static uint16_t merge(const ime_keypad_layout *l, uint16_t last, uint16_t v) {
    (void)l;
    uint16_t r = rule(ARAEA_RULES, NR(ARAEA_RULES), last, v);
    if (!r && is_vow(last) && is_vow(v)) r = rule(VOWEL_RULES, NR(VOWEL_RULES), last, v);
    return r;
}

/* Replay seq[0..n) through a scratch dubeolsik composer.
 * out = committed chars (ncommit of them) followed by the preedit.
 * *start = index of the element that begins the composer's current syllable;
 * *split = that element is a double final whose second half alone begins it. */
static size_t replay(const ime_ctx *c, size_t n, uint16_t *out, size_t *ncommit, size_t *start,
                     int *split) {
    ime_ctx s;
    ime_init(&s, IME_HANGUL_2BEOL);
    size_t on = 0, st = 0;
    int sp = 0;
    int pending = 0;
    for (size_t i = 0; i < n; i++) {
        uint16_t e = c->seq[i];
        uint8_t before = s.commit_len;
        if (is_araea(e)) {
            if (i == n - 1) { pending = e == AR ? 1 : 2; break; }
            hangul_flush(&s);                 /* ㆍ followed by a consonant: literal */
            ime_internal_commit_char(&s, AR);
            if (e == ARAEA2) ime_internal_commit_char(&s, AR);
            st = i + 1;
            sp = 0;
        } else {
            hangul_key(&s, e);
            if (s.commit_len > before) {
                if (s.cho < 0 && s.jung < 0) st = i + 1;   /* ㄺ alone: it was committed too */
                else st = (is_vow(e) && s.cho >= 0) ? i - 1 : i;
                sp = st + 1 == i && compound_tail(c->seq[st]) != 0;
            }
        }
        on += ime_take_commit(&s, out + on, IME_COMMIT_MAX);
    }
    *ncommit = on;
    if (start) *start = st;
    if (split) *split = sp;
    uint16_t cur = hangul_current(&s);
    if (cur) out[on++] = cur;
    while (pending--) out[on++] = AR;
    return on;
}

/* commit what the last element can no longer change */
static ime_result settle(ime_ctx *c) {
    if (c->seq_len < 2) return IME_OK;
    uint16_t buf[IME_SEQ_MAX * 2 + 4];
    size_t nc, st;
    int split;
    replay(c, c->seq_len - 1u, buf, &nc, &st, &split);
    if (nc == 0 || st == 0) return IME_OK;
    ime_result r = IME_COMMITTED;
    for (size_t i = 0; i < nc; i++)
        if (ime_internal_commit_char(c, buf[i]) == IME_FULL) r = IME_FULL;
    memmove(c->seq, c->seq + st, (c->seq_len - st) * sizeof(uint16_t));
    c->seq_len = (uint8_t)(c->seq_len - st);
    if (split) c->seq[0] = compound_tail(c->seq[0]);   /* 갃+ㅏ: 각 is out, ㅅ starts 사 */
    c->tap_prev_len = (uint8_t)(c->tap_prev_len >= st ? c->tap_prev_len - st : 0);
    return r;
}

static void apply_elem(ime_ctx *c, const ime_keypad_layout *l, uint16_t v) {
    if (c->seq_len > 0) {
        uint16_t last = c->seq[c->seq_len - 1];
        if ((is_vow(last) || is_araea(last)) && (is_vow(v) || is_araea(v))) {
            uint16_t m = merge(l, last, v);
            if (m) { c->seq[c->seq_len - 1] = m; return; }
        }
    }
    if (c->seq_len >= IME_SEQ_MAX) kp_flush(c);
    c->seq[c->seq_len++] = v;
}

static ime_result result(const ime_ctx *c, uint8_t before, ime_result r) {
    if (r == IME_FULL) return r;
    return c->commit_len != before ? IME_COMMITTED : IME_OK;
}

static size_t cycle_len(const uint16_t *k) {
    size_t n = 0;
    while (n < 4 && k[n]) n++;
    return n;
}

static void tap_restore(ime_ctx *c) {
    c->seq_len = c->tap_prev_len;
    if (c->seq_len > 0) c->seq[c->seq_len - 1] = c->tap_prev;
}

ime_result kp_key(ime_ctx *c, uint32_t key) {
    const ime_keypad_layout *l = layout(c);
    uint8_t before = c->commit_len;
    if (!l) return IME_IGNORED;
    if (key == IME_KEY_NEXT) { c->tap_key = 0; return IME_OK; }
    if (key == IME_KEY_TOGGLE_BACK) {
        if (!c->tap_key) return IME_IGNORED;
        const uint16_t *cyc = l->keys[c->tap_key - 1];
        size_t n = cycle_len(cyc);
        tap_restore(c);
        c->tap_index = (uint8_t)((c->tap_index + n - 1) % n);
        apply_elem(c, l, cyc[c->tap_index]);
        return result(c, before, settle(c));
    }
    if (key >= IME_KEY_PAD(0) && key <= IME_KEY_PAD_HASH) {
        int k = (int)(key - IME_KEY_BASE);
        const uint16_t *cyc = l->keys[k];
        size_t n = cycle_len(cyc);
        if (n == 0) return IME_IGNORED;
        if (n >= 2 && c->tap_key == k + 1) {                 /* same key again: next in cycle */
            tap_restore(c);
            c->tap_index = (uint8_t)((c->tap_index + 1) % n);
        } else {
            c->tap_key = n >= 2 ? (uint8_t)(k + 1) : 0;
            c->tap_index = 0;
            c->tap_prev_len = c->seq_len;
            c->tap_prev = c->seq_len ? c->seq[c->seq_len - 1] : 0;
        }
        apply_elem(c, l, cyc[c->tap_index]);
        return result(c, before, settle(c));
    }
    if ((is_cons((uint16_t)key) || is_vow((uint16_t)key) || key == AR) && key <= 0xFFFF) {
        c->tap_key = 0;                                       /* direct jamo (touch UI) */
        apply_elem(c, l, (uint16_t)key);
        return result(c, before, settle(c));
    }
    if (key == ' ' && c->seq_len) {                           /* Samsung 천지인: the first space only */
        kp_flush(c);                                          /* ends the syllable (학교: ㄱ ␣ ㄱ), */
        return result(c, before, IME_OK);                     /* the next one is a real space */
    }
    kp_flush(c);
    if (key > 0xFFFF) return result(c, before, IME_OK);
    return ime_internal_commit_char(c, (uint16_t)key) == IME_FULL ? IME_FULL : IME_COMMITTED;
}

ime_result kp_backspace(ime_ctx *c) {
    c->tap_key = 0;
    if (!c->seq_len) return IME_IGNORED;
    c->seq_len--;
    return IME_OK;
}

void kp_flush(ime_ctx *c) {
    uint16_t buf[IME_SEQ_MAX * 2 + 4];
    size_t nc, n = replay(c, c->seq_len, buf, &nc, NULL, NULL);
    c->seq_len = 0;
    c->tap_key = 0;
    for (size_t i = 0; i < n; i++) ime_internal_commit_char(c, buf[i]);
}

size_t kp_preedit(const ime_ctx *c, uint16_t *out, size_t cap) {
    uint16_t buf[IME_SEQ_MAX * 2 + 4];
    size_t nc, n = replay(c, c->seq_len, buf, &nc, NULL, NULL);
    if (n > cap) n = cap;
    memcpy(out, buf, n * sizeof(uint16_t));
    return n;
}
