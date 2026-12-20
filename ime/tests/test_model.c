/* Property tests against small reference models written only for this file.
 *
 *  - 두벌식: a model that keeps the preedit as one Unicode code point and does
 *    all the work with Hangul syllable arithmetic (0xAC00 + (L*21+V)*28+T) and
 *    jamo tables written as strings.  Every key sequence of length 1..4 over all
 *    51 compatibility jamo, space, a conjoining jamo and Backspace is compared
 *    after every key (committed + preedit, ime_composing, the Backspace result,
 *    and ime_flush), then long random sequences.
 *  - 천지인: a model that never commits early.  It keeps every jamo element,
 *    vowels as stroke strings (ㅣ ㆍ ㅡ), and renders them through the 두벌식
 *    composer.  The engine commits syllables that can no longer change and cuts
 *    them from its sequence; that must never change what the user sees.
 *  - IME_FULL contract: for every mode, a caller that takes the commit buffer
 *    only when ime_key / ime_cand_select / ime_flush return IME_FULL must end
 *    with the same text as one that takes it after every key.
 *
 * usage: test_model [fixture dir]   (make test runs it with build/)
 */
#include <stdio.h>
#include <string.h>
#include "ime.h"

static int failures, total;
static uint32_t seed = 20261212u;

static uint32_t rnd(void) {
    seed = seed * 1103515245u + 12345u;
    return seed >> 8;
}

static size_t utf8_decode(const char *s, uint16_t *out, size_t cap) {
    const unsigned char *p = (const unsigned char *)s;
    size_t n = 0;
    while (*p && n < cap) {
        uint16_t ch;
        if (*p < 0x80) ch = *p++;
        else if ((*p & 0xE0) == 0xC0) { ch = (uint16_t)(((p[0] & 0x1F) << 6) | (p[1] & 0x3F)); p += 2; }
        else { ch = (uint16_t)(((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F)); p += 3; }
        out[n++] = ch;
    }
    return n;
}

static void to_utf8(const uint16_t *s, size_t n, char *out) {
    for (size_t i = 0; i < n; i++) {
        uint32_t c = s[i];
        if (c < 0x80) *out++ = (char)c;
        else if (c < 0x800) { *out++ = (char)(0xC0 | (c >> 6)); *out++ = (char)(0x80 | (c & 0x3F)); }
        else { *out++ = (char)(0xE0 | (c >> 12)); *out++ = (char)(0x80 | ((c >> 6) & 0x3F)); *out++ = (char)(0x80 | (c & 0x3F)); }
    }
    *out = 0;
}

static void key_name(uint32_t k, char *out) {
    if (k == '\b') strcpy(out, "<BS>");
    else if (k >= IME_KEY_PAD(0) && k <= IME_KEY_PAD(9)) sprintf(out, "%u", (unsigned)(k - IME_KEY_BASE));
    else if (k == IME_KEY_PAD_STAR) strcpy(out, "*");
    else if (k == IME_KEY_PAD_HASH) strcpy(out, "#");
    else if (k == IME_KEY_NEXT) strcpy(out, ">");
    else if (k == IME_KEY_TOGGLE_BACK) strcpy(out, "<");
    else if (k == IME_KEY_JA_MODIFY) strcpy(out, "@");
    else if (k == 0) strcpy(out, "<CAND>");
    else if (k > 0xFFFF) sprintf(out, "<%#x>", (unsigned)k);
    else { uint16_t u = (uint16_t)k; to_utf8(&u, 1, out); }
}

static void keys_name(const uint32_t *k, size_t n, char *out) {
    *out = 0;
    for (size_t i = 0; i < n && strlen(out) < 900; i++) key_name(k[i], out + strlen(out));
}

/* report the first few failures of one group, count all of them */
static int group_bad;
static void fail(const char *group, const uint32_t *k, size_t n, const uint16_t *want, size_t wn,
                 const uint16_t *got, size_t gn, const char *note) {
    char ks[1024], a[512], b[512];
    if (group_bad++ >= 5) return;
    keys_name(k, n, ks);
    to_utf8(want, wn, a);
    to_utf8(got, gn, b);
    printf("FAIL %s keys=\"%s\" want=\"%s\" got=\"%s\" %s\n", group, ks, a, b, note);
}
static void group_end(const char *group, long cases) {
    total++;
    if (group_bad) {
        failures++;
        printf("FAIL %s: %d of %ld cases\n", group, group_bad, cases);
    }
    group_bad = 0;
}

/* =====================================================================
 * 두벌식 reference model
 * ===================================================================== */
static uint16_t INI[19], FIN[28], CFIN[11][3], CMED[7][3];

static void model_tables(void) {
    uint16_t t[64];
    size_t n;
    utf8_decode("ㄱㄲㄴㄷㄸㄹㅁㅂㅃㅅㅆㅇㅈㅉㅊㅋㅌㅍㅎ", INI, 19);
    FIN[0] = 0;
    utf8_decode("ㄱㄲㄳㄴㄵㄶㄷㄹㄺㄻㄼㄽㄾㄿㅀㅁㅂㅄㅅㅆㅇㅈㅊㅋㅌㅍㅎ", FIN + 1, 27);
    n = utf8_decode("ㄱㅅㄳㄴㅈㄵㄴㅎㄶㄹㄱㄺㄹㅁㄻㄹㅂㄼㄹㅅㄽㄹㅌㄾㄹㅍㄿㄹㅎㅀㅂㅅㅄ", t, 64);
    for (size_t i = 0; i < n / 3; i++) memcpy(CFIN[i], t + 3 * i, sizeof CFIN[i]);
    n = utf8_decode("ㅗㅏㅘㅗㅐㅙㅗㅣㅚㅜㅓㅝㅜㅔㅞㅜㅣㅟㅡㅣㅢ", t, 64);
    for (size_t i = 0; i < n / 3; i++) memcpy(CMED[i], t + 3 * i, sizeof CMED[i]);
}

static int ini_of(uint16_t j) { for (int i = 0; i < 19; i++) if (INI[i] == j) return i; return -1; }
static int fin_of(uint16_t j) { for (int i = 1; i < 28; i++) if (FIN[i] == j) return i; return 0; }
static int is_cons(uint32_t k) { return k >= 0x3131 && k <= 0x314E; }
static int is_vow(uint32_t k) { return k >= 0x314F && k <= 0x3163; }
static int is_syl(uint16_t s) { return s >= 0xAC00 && s <= 0xD7A3; }
static uint16_t syl(int l, int v, int t) { return (uint16_t)(0xAC00 + (l * 21 + v) * 28 + t); }

typedef struct {
    uint16_t text[256];   /* what the text field holds */
    size_t tn;
    uint16_t pre;         /* preedit: 0, a jamo or a syllable */
    uint16_t undo[8];     /* preedit before each step of this syllable */
    int un;
} hmodel;

static void m_commit(hmodel *m, uint16_t ch) { if (m->tn < 256) m->text[m->tn++] = ch; }
static void m_end(hmodel *m) {
    if (m->pre) m_commit(m, m->pre);
    m->pre = 0;
    m->un = 0;
}
static void m_step(hmodel *m, uint16_t next) {
    if (m->un < 8) m->undo[m->un++] = m->pre;
    m->pre = next;
}

/* returns 1 when Backspace had nothing to delete in the preedit */
static int m_key(hmodel *m, uint32_t k) {
    uint16_t p = m->pre;
    int s = is_syl(p), L = s ? (p - 0xAC00) / 588 : -1, V = s ? (p - 0xAC00) / 28 % 21 : -1,
        T = s ? (p - 0xAC00) % 28 : 0;
    if (k == '\b') {
        if (!p) {                          /* the text field deletes one character */
            if (m->tn) m->tn--;
            return 1;
        }
        m->pre = m->un ? m->undo[--m->un] : 0;
        return 0;
    }
    if (is_cons(k)) {
        if (s && T == 0 && fin_of((uint16_t)k)) { m_step(m, (uint16_t)(p + fin_of((uint16_t)k))); return 0; }
        if (s && T) {
            for (int i = 0; i < 11; i++)
                if (CFIN[i][0] == FIN[T] && CFIN[i][1] == k) {
                    m_step(m, (uint16_t)(p - T + fin_of(CFIN[i][2])));
                    return 0;
                }
        }
        m_end(m);
        if (ini_of((uint16_t)k) >= 0) m_step(m, (uint16_t)k);
        else m_commit(m, (uint16_t)k);
        return 0;
    }
    if (is_vow(k)) {
        uint16_t cur = s && T == 0 ? (uint16_t)(0x314F + V) : is_vow(p) ? p : 0;
        for (int i = 0; cur && i < 7; i++)
            if (CMED[i][0] == cur && CMED[i][1] == k) {
                m_step(m, s ? syl(L, CMED[i][2] - 0x314F, 0) : CMED[i][2]);
                return 0;
            }
        if (is_cons(p)) { m_step(m, syl(ini_of(p), (int)k - 0x314F, 0)); return 0; }
        if (s && T) {                      /* the final (or its second half) moves on */
            uint16_t keep = 0, move = FIN[T];
            for (int i = 0; i < 11; i++)
                if (CFIN[i][2] == FIN[T]) { keep = CFIN[i][0]; move = CFIN[i][1]; }
            m->pre = (uint16_t)(p - T + (keep ? fin_of(keep) : 0));
            m_end(m);
            m_step(m, move);
            m_step(m, syl(ini_of(move), (int)k - 0x314F, 0));
            return 0;
        }
        m_end(m);
        m_step(m, (uint16_t)k);
        return 0;
    }
    m_end(m);
    if (k <= 0xFFFF) m_commit(m, (uint16_t)k);
    return 0;
}

static size_t m_visible(const hmodel *m, uint16_t *out) {
    memcpy(out, m->text, m->tn * sizeof(uint16_t));
    size_t n = m->tn;
    if (m->pre) out[n++] = m->pre;
    return n;
}

/* engine side of one step: key, take, the text-field Backspace */
typedef struct {
    ime_ctx c;
    uint16_t text[256];
    size_t tn;
} field;

static ime_result f_key(field *f, uint32_t k) {
    ime_result r = k == '\b' ? ime_backspace(&f->c) : ime_key(&f->c, k);
    if (k == '\b' && r == IME_IGNORED && f->tn) f->tn--;
    f->tn += ime_take_commit(&f->c, f->text + f->tn, 256 - f->tn);
    return r;
}

static size_t f_visible(const field *f, uint16_t *out) {
    memcpy(out, f->text, f->tn * sizeof(uint16_t));
    return f->tn + ime_preedit(&f->c, out + f->tn, IME_PREEDIT_MAX);
}

static int same(const uint16_t *a, size_t an, const uint16_t *b, size_t bn) {
    return an == bn && memcmp(a, b, an * sizeof(uint16_t)) == 0;
}

/* compare one step; returns 0 on mismatch */
static int h_compare(const char *group, const field *f, const hmodel *m, ime_result r, int m_ign,
                     const uint32_t *k, size_t n) {
    uint16_t a[300], b[300];
    size_t an = m_visible(m, a), bn = f_visible(f, b);
    if (!same(a, an, b, bn)) { fail(group, k, n, a, an, b, bn, ""); return 0; }
    if (ime_composing(&f->c) != (m->pre != 0)) { fail(group, k, n, a, an, b, bn, "(ime_composing)"); return 0; }
    if (k[n - 1] == '\b' && (r == IME_IGNORED) != m_ign) { fail(group, k, n, a, an, b, bn, "(Backspace result)"); return 0; }
    if (k[n - 1] != '\b' && r == IME_FULL) { fail(group, k, n, a, an, b, bn, "(IME_FULL)"); return 0; }
    /* Enter here: everything visible is committed, nothing left composing */
    field g = *f;
    ime_flush(&g.c);
    g.tn += ime_take_commit(&g.c, g.text + g.tn, 256 - g.tn);
    if (!same(a, an, g.text, g.tn) || ime_composing(&g.c)) { fail(group, k, n, a, an, g.text, g.tn, "(after ime_flush)"); return 0; }
    return 1;
}

static uint32_t H_ALPHA[54];
static long h_cases;

static void h_dfs(field *f, hmodel *m, uint32_t *k, size_t depth, size_t max) {
    if (depth == max) return;
    for (int i = 0; i < 54; i++) {
        field f2 = *f;
        hmodel m2 = *m;
        k[depth] = H_ALPHA[i];
        ime_result r = f_key(&f2, H_ALPHA[i]);
        int ign = m_key(&m2, H_ALPHA[i]);
        h_cases++;
        if (h_compare("2beol exhaustive", &f2, &m2, r, ign, k, depth + 1)) h_dfs(&f2, &m2, k, depth + 1, max);
    }
}

static void test_2beol_model(void) {
    model_tables();
    for (int i = 0; i < 51; i++) H_ALPHA[i] = 0x3131u + (uint32_t)i;
    H_ALPHA[51] = ' ';
    H_ALPHA[52] = 0x1100;                       /* conjoining ᄀ: not a dubeolsik key, passed through */
    H_ALPHA[53] = '\b';

    field f;
    hmodel m;
    uint32_t k[64];
    memset(&f, 0, sizeof f);
    memset(&m, 0, sizeof m);
    ime_init(&f.c, IME_HANGUL_2BEOL);
    h_cases = 0;
    h_dfs(&f, &m, k, 0, 4);                     /* 54 + 54^2 + 54^3 + 54^4 = 8.66 million key sequences */
    group_end("2beol exhaustive (length 1..4)", h_cases);

    /* long random typing, weighted towards syllables and Backspace */
    h_cases = 0;
    for (int t = 0; t < 20000 && !group_bad; t++) {
        size_t n = 1 + rnd() % 60;
        memset(&f, 0, sizeof f);
        memset(&m, 0, sizeof m);
        ime_init(&f.c, IME_HANGUL_2BEOL);
        for (size_t i = 0; i < n; i++) {
            uint32_t r = rnd() % 100;
            k[i] = r < 45 ? 0x3131u + rnd() % 30 : r < 85 ? 0x314Fu + rnd() % 21 : r < 95 ? '\b' : ' ';
            ime_result res = f_key(&f, k[i]);
            int ign = m_key(&m, k[i]);
            h_cases++;
            if (!h_compare("2beol random", &f, &m, res, ign, k, i + 1)) break;
        }
    }
    group_end("2beol random (20000 x up to 60 keys)", h_cases);
}

/* =====================================================================
 * 천지인 reference model
 * ===================================================================== */
/* vowels as strokes: i = ㅣ, a = ㆍ, e = ㅡ (Samsung 천지인) */
static const struct { const char *s; uint16_t v; } STROKES[] = {
    {"i", 0x3163}, {"e", 0x3161}, {"ia", 0x314F}, {"iaa", 0x3151}, {"ai", 0x3153}, {"aai", 0x3155},
    {"ae", 0x3157}, {"aae", 0x315B}, {"ea", 0x315C}, {"eaa", 0x3160}, {"iai", 0x3150}, {"iaai", 0x3152},
    {"aii", 0x3154}, {"aaii", 0x3156}, {"aei", 0x315A}, {"aeia", 0x3158}, {"aeiai", 0x3159},
    {"eai", 0x315F}, {"eaai", 0x315D}, {"eaaii", 0x315E}, {"ei", 0x3162},
    {"a", 0}, {"aa", 0},                        /* ㆍ, ㆍㆍ: still waiting */
};
#define NSTROKES (sizeof STROKES / sizeof STROKES[0])

static int stroke_known(const char *s) {
    for (size_t i = 0; i < NSTROKES; i++) if (!strcmp(STROKES[i].s, s)) return 1;
    return 0;
}
static uint16_t stroke_vowel(const char *s) {
    for (size_t i = 0; i < NSTROKES; i++) if (!strcmp(STROKES[i].s, s)) return STROKES[i].v;
    return 0;
}

typedef struct {
    uint16_t cons;        /* consonant jamo, or 0 for a vowel element */
    char strokes[8];
} kelem;

typedef struct {
    uint16_t text[256];
    size_t tn;
    kelem e[64];
    size_t n;
    int tap, idx;         /* multi-tap: pad key + 1 (0 = none), position in its cycle */
} kmodel;

static const char *const CYCLE[10] = {"ㅇㅁ", "", "", "", "ㄱㅋㄲ", "ㄴㄹ", "ㄷㅌㄸ", "ㅂㅍㅃ", "ㅅㅎㅆ", "ㅈㅊㅉ"};

static size_t render(const kmodel *m, uint16_t *out) {
    ime_ctx s;
    size_t on = 0;
    int pending = 0;
    ime_init(&s, IME_HANGUL_2BEOL);
    for (size_t i = 0; i < m->n; i++) {
        const kelem *e = &m->e[i];
        if (e->cons) ime_key(&s, e->cons);
        else if (stroke_vowel(e->strokes)) ime_key(&s, stroke_vowel(e->strokes));
        else {                                    /* ㆍ / ㆍㆍ: pending at the end, literal before anything else */
            int a = (int)strlen(e->strokes);
            if (i + 1 == m->n) { pending = a; break; }
            ime_flush(&s);
            on += ime_take_commit(&s, out + on, IME_COMMIT_MAX);
            while (a--) out[on++] = 0x318D;
            continue;
        }
        on += ime_take_commit(&s, out + on, IME_COMMIT_MAX);
    }
    on += ime_preedit(&s, out + on, IME_PREEDIT_MAX);
    while (pending--) out[on++] = 0x318D;
    return on;
}

static void km_stroke(kmodel *m, char st) {
    if (m->n && !m->e[m->n - 1].cons) {
        char s[16];
        snprintf(s, sizeof s, "%s%c", m->e[m->n - 1].strokes, st);
        if (!strcmp(s, "aaa")) strcpy(s, "a");     /* ㆍㆍㆍ = ㆍ */
        if (stroke_known(s)) { strcpy(m->e[m->n - 1].strokes, s); return; }
    }
    m->e[m->n].cons = 0;
    m->e[m->n].strokes[0] = st;
    m->e[m->n].strokes[1] = 0;
    m->n++;
}

static void km_cons(kmodel *m, uint16_t j) {
    m->e[m->n].cons = j;
    m->e[m->n].strokes[0] = 0;
    m->n++;
}

static void km_commit_all(kmodel *m) {
    m->tn += render(m, m->text + m->tn);
    m->n = 0;
}

static void km_key(kmodel *m, uint32_t k) {
    uint16_t cyc[4];
    if (k >= IME_KEY_PAD(0) && k <= IME_KEY_PAD(9)) {
        int d = (int)(k - IME_KEY_BASE);
        if (d >= 1 && d <= 3) { m->tap = 0; km_stroke(m, "iae"[d - 1]); return; }
        int n = (int)utf8_decode(CYCLE[d], cyc, 4);
        if (m->tap == d + 1) {
            m->idx = (m->idx + 1) % n;
            m->e[m->n - 1].cons = cyc[m->idx];
        } else {
            m->tap = d + 1;
            m->idx = 0;
            km_cons(m, cyc[0]);
        }
        return;
    }
    if (k == IME_KEY_PAD_STAR || k == IME_KEY_PAD_HASH) return;   /* unassigned: nothing changes */
    if (k == IME_KEY_NEXT) { m->tap = 0; return; }
    if (k == IME_KEY_TOGGLE_BACK) {
        if (!m->tap) return;
        int n = (int)utf8_decode(CYCLE[m->tap - 1], cyc, 4);
        m->idx = (m->idx + n - 1) % n;
        m->e[m->n - 1].cons = cyc[m->idx];
        return;
    }
    m->tap = 0;
    if (is_cons(k)) { km_cons(m, (uint16_t)k); return; }            /* direct jamo (touch UI) */
    if (k == ' ' && m->n) { km_commit_all(m); return; }               /* Samsung: first space only ends */
    km_commit_all(m);
    if (k <= 0xFFFF) m->text[m->tn++] = (uint16_t)k;
}

static size_t km_visible(const kmodel *m, uint16_t *out) {
    memcpy(out, m->text, m->tn * sizeof(uint16_t));
    return m->tn + render(m, out + m->tn);
}

static uint32_t K_ALPHA[16];
static long k_cases;

static int k_compare(const char *group, const field *f, const kmodel *m, const uint32_t *k, size_t n) {
    uint16_t a[400], b[400];
    size_t an = km_visible(m, a), bn = f_visible(f, b);
    if (!same(a, an, b, bn)) { fail(group, k, n, a, an, b, bn, ""); return 0; }
    if (ime_composing(&f->c) != (m->n != 0)) { fail(group, k, n, a, an, b, bn, "(ime_composing)"); return 0; }
    return 1;
}

static void k_dfs(field *f, kmodel *m, uint32_t *k, size_t depth, size_t max, int nalpha) {
    if (depth == max) return;
    for (int i = 0; i < nalpha; i++) {
        field f2 = *f;
        kmodel m2 = *m;
        k[depth] = K_ALPHA[i];
        f_key(&f2, K_ALPHA[i]);
        km_key(&m2, K_ALPHA[i]);
        k_cases++;
        if (k_compare("cheonjiin exhaustive", &f2, &m2, k, depth + 1)) k_dfs(&f2, &m2, k, depth + 1, max, nalpha);
    }
}

static void test_cheonjiin_model(void) {
    field f;
    kmodel m;
    uint32_t k[128];
    int na = 0;
    for (int d = 0; d < 10; d++) K_ALPHA[na++] = IME_KEY_PAD(d);
    K_ALPHA[na++] = IME_KEY_NEXT;
    K_ALPHA[na++] = IME_KEY_TOGGLE_BACK;
    K_ALPHA[na++] = ' ';
    K_ALPHA[na++] = 0x313A;                         /* ㄺ sent directly */

    memset(&f, 0, sizeof f);
    memset(&m, 0, sizeof m);
    ime_init(&f.c, IME_HANGUL_CHEONJIIN);
    k_cases = 0;
    k_dfs(&f, &m, k, 0, 6, na);                     /* 14^1 .. 14^6: 8.1 million key sequences */
    group_end("cheonjiin exhaustive (length 1..6)", k_cases);

    /* long random typing: mostly pad keys, some direct (double) consonants, '*', '!' */
    k_cases = 0;
    for (int t = 0; t < 30000 && !group_bad; t++) {
        size_t n = 1 + rnd() % 80;
        memset(&f, 0, sizeof f);
        memset(&m, 0, sizeof m);
        ime_init(&f.c, IME_HANGUL_CHEONJIIN);
        for (size_t i = 0; i < n; i++) {
            uint32_t r = rnd() % 100;
            k[i] = r < 30 ? IME_KEY_PAD(1 + rnd() % 3)       /* vowel strokes */
                 : r < 70 ? IME_KEY_PAD(rnd() % 10)
                 : r < 78 ? IME_KEY_NEXT
                 : r < 83 ? IME_KEY_TOGGLE_BACK
                 : r < 90 ? 0x3131u + rnd() % 30              /* direct consonant, ㄳ ㄺ … included */
                 : r < 95 ? ' '
                 : r < 98 ? IME_KEY_PAD_STAR : '!';
            f_key(&f, k[i]);
            km_key(&m, k[i]);
            k_cases++;
            if (!k_compare("cheonjiin random", &f, &m, k, i + 1)) break;
            if (m.n >= 60) break;
        }
    }
    group_end("cheonjiin random (30000 x up to 80 keys)", k_cases);
}

/* =====================================================================
 * IME_FULL contract across modes
 * ===================================================================== */
static unsigned char dict_mem[4][4096];
static ime_dict dicts[4];
static int dicts_ok;
static ime_cand_list cl_a, cl_b;

static void load_dicts(const char *dir) {
    static const char *names[4] = {"fixture_ja.imd", "fixture_zh.imd", "fixture_abbr.imd", "fixture_cj.imd"};
    dicts_ok = 1;
    for (int i = 0; i < 4; i++) {
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
        FILE *fp = fopen(path, "rb");
        if (!fp) { printf("missing %s\n", path); dicts_ok = 0; continue; }
        size_t n = fread(dict_mem[i], 1, sizeof(dict_mem[i]), fp);
        fclose(fp);
        if (ime_dict_open_memory(&dicts[i], dict_mem[i], n) != 0) { printf("bad %s\n", path); dicts_ok = 0; }
    }
}

static uint32_t random_key(ime_mode mode) {
    static const char punct[] = "'`^\"~ ,.-[]!";
    uint32_t r = rnd() % 100, x = rnd();
    switch (mode) {
    case IME_HANGUL_2BEOL: return r < 90 ? 0x3131u + x % 51 : r < 95 ? ' ' : '!';
    case IME_HANGUL_CHEONJIIN:
    case IME_JA_TOGGLE: return r < 80 ? IME_KEY_PAD(x % 12) : r < 88 ? IME_KEY_NEXT + x % 2 : r < 94 ? ' ' : '!';
    case IME_JA_KANA: return r < 80 ? 0x3041u + x % 86 : r < 90 ? (r & 1 ? 0x309Bu : IME_KEY_JA_MODIFY) : r < 95 ? 0x30FCu : '!';
    case IME_ZH_ZHUYIN: return r < 70 ? 0x3105u + x % 37 : r < 85 ? (uint32_t)"1qaz2wsx3467"[x % 12] : r < 95 ? 0x02C7u : ' ';
    case IME_LATIN_DEADKEY: return r < 40 ? (uint32_t)punct[x % 5] : r < 90 ? 'a' + x % 26 : ' ';
    default: return r < 80 ? 'a' + x % 26 : (uint32_t)punct[x % (sizeof punct - 1)];
    }
}

/* run one key stream two ways; key 0 = pick a candidate, '\b' = Backspace */
static void test_full_contract(void) {
    static const ime_mode modes[] = {
        IME_LATIN, IME_HANGUL_2BEOL, IME_ROMAJI_HIRAGANA, IME_ROMAJI_KATAKANA, IME_HANGUL_CHEONJIIN,
        IME_JA_KANA, IME_JA_TOGGLE, IME_JA_ROMAJI, IME_ZH_PINYIN, IME_ZH_ZHUYIN, IME_ZH_CANGJIE,
        IME_ZH_QUICK, IME_CYRILLIC_RU, IME_LATIN_DEADKEY,
    };
    static uint16_t ta[8192], tb[8192];
    static uint32_t k[400];
    for (unsigned mi = 0; mi < sizeof modes / sizeof modes[0]; mi++) {
        ime_mode mode = modes[mi];
        long cases = 0, eager_full = 0;
        for (int t = 0; t < 600 && !group_bad; t++) {
            ime_ctx a, b;
            size_t an = 0, bn = 0, n = 1 + rnd() % 400;
            ime_init(&a, mode);
            ime_init(&b, mode);
            int d = (mode == IME_ZH_CANGJIE || mode == IME_ZH_QUICK) ? 3 : mode >= IME_ZH_PINYIN ? 1 : 0;
            if (dicts_ok) {
                ime_attach_dict(&a, 0, &dicts[d]);
                ime_attach_dict(&b, 0, &dicts[d]);
                ime_attach_dict(&a, 1, &dicts[2]);
                ime_attach_dict(&b, 1, &dicts[2]);
            }
            int ok = 1;
            for (size_t i = 0; i < n && ok; i++) {
                uint32_t r = rnd() % 100;
                k[i] = r < 6 ? '\b' : r < 10 ? 0 : random_key(mode);
                uint32_t pick = rnd();
                /* a: take after every key.  Even then IME_FULL can come back in the
                 * reading modes: a full 32-unit reading plus the key that ends it is 33
                 * units (docs/API.md).  Take and send the same key again. */
                ime_result ra;
                if (k[i] == '\b') {
                    if (ime_backspace(&a) == IME_IGNORED && an) an--;
                } else if (k[i] == 0) {
                    size_t c = ime_candidates(&a, &cl_a);
                    if (c && ime_cand_select(&a, &cl_a, pick % c) == IME_FULL) eager_full++;
                } else {
                    for (int tries = 0; (ra = ime_key(&a, k[i])) == IME_FULL && tries < 3; tries++) {
                        eager_full++;
                        an += ime_take_commit(&a, ta + an, 8192 - an);
                    }
                }
                an += ime_take_commit(&a, ta + an, 8192 - an);
                /* b: take only when told to (or when Backspace must reach the text field) */
                ime_result rb;
                int tries = 0;
                if (k[i] == '\b') {
                    if (ime_backspace(&b) == IME_IGNORED) {
                        bn += ime_take_commit(&b, tb + bn, 8192 - bn);
                        if (bn) bn--;
                    }
                } else if (k[i] == 0) {
                    size_t c = ime_candidates(&b, &cl_b);
                    while (c && (rb = ime_cand_select(&b, &cl_b, pick % c)) == IME_FULL && tries++ < 3)
                        bn += ime_take_commit(&b, tb + bn, 8192 - bn);
                    if (tries > 2) ok = 0;
                } else {
                    while ((rb = ime_key(&b, k[i])) == IME_FULL && tries++ < 3)
                        bn += ime_take_commit(&b, tb + bn, 8192 - bn);
                    if (tries > 2) ok = 0;
                }
                cases++;
                /* what the user sees must not depend on when the buffer is taken */
                uint16_t va[8300], vb[8300];
                size_t van = an, vbn = bn;
                memcpy(va, ta, an * sizeof(uint16_t));
                memcpy(vb, tb, bn * sizeof(uint16_t));
                memcpy(vb + vbn, b.commit, b.commit_len * sizeof(uint16_t));
                vbn += b.commit_len;
                van += ime_preedit(&a, va + van, IME_PREEDIT_MAX);
                vbn += ime_preedit(&b, vb + vbn, IME_PREEDIT_MAX);
                if (!ok || !same(va, van, vb, vbn)) {
                    char what[64];
                    size_t from = i > 30 ? i - 30 : 0, cut = van > 50 ? van - 50 : 0, cutb = vbn > 50 ? vbn - 50 : 0;
                    snprintf(what, sizeof what, "full-contract mode=%d key#%u (last 30 keys, last 50 units)", mode, (unsigned)i);
                    fail(what, k + from, i + 1 - from, va + cut, van - cut, vb + cutb, vbn - cutb, ok ? "" : "(FULL forever)");
                    break;
                }
                if (an > 8000 || bn > 8000) break;
            }
            /* Enter, then compare */
            for (int tries = 0; ime_flush(&a) == IME_FULL && tries < 4; tries++)
                an += ime_take_commit(&a, ta + an, 8192 - an);
            an += ime_take_commit(&a, ta + an, 8192 - an);
            for (int tries = 0; ime_flush(&b) == IME_FULL && tries < 4; tries++)
                bn += ime_take_commit(&b, tb + bn, 8192 - bn);
            bn += ime_take_commit(&b, tb + bn, 8192 - bn);
            if (!same(ta, an, tb, bn) || ime_composing(&b) || ime_composing(&a)) {
                char what[64];
                snprintf(what, sizeof what, "full-contract mode=%d after ime_flush", mode);
                fail(what, k, n < 40 ? n : 40, ta, an < 60 ? an : 60, tb, bn < 60 ? bn : 60, "");
            }
        }
        /* outside the reading modes a caller that takes after every key never sees IME_FULL */
        if (eager_full && !(mode >= IME_JA_KANA && mode <= IME_ZH_QUICK) && group_bad++ < 5)
            printf("FAIL mode=%d: IME_FULL %ld times with an empty commit buffer\n", mode, eager_full);
        char what[80];
        snprintf(what, sizeof what, "IME_FULL contract mode=%d (600 x up to 400 keys)", mode);
        group_end(what, cases);
    }
}


/* =====================================================================
 * Many-block dictionary (build/fixture_multi.imd from tests/gen_multiblock.py)
 * ===================================================================== */
static uint32_t fnv(const char *k) {
    uint32_t h = 2166136261u;
    while (*k) h = (h ^ (unsigned char)*k++) * 16777619u;
    return h;
}

/* the candidates gen_multiblock.py wrote for key k, as the lookup lists them
 * (longer than IME_COMMIT_MAX left out, duplicates once) */
typedef struct { uint16_t t[80]; size_t n; } cand_t;
static size_t expect_cands(const char *k, cand_t *out) {
    uint32_t h = fnv(k);
    size_t cnt = 0, kn = strlen(k);
    if (h % 7 == 0 || kn > IME_DICT_KEY_MAX) return 0;
    for (uint32_t j = 0; j < 1 + h % 4; j++) {
        size_t n = 1 + (h >> (4 + j)) % 3;
        if (j == 2 && h % 11 == 0) n = 33;
        for (size_t i = 0; i < n; i++) out[cnt].t[i] = (uint16_t)(0x4E00 + ((uint64_t)h * (j + 1) + 31 * i) % 0x5000);
        out[cnt].n = n;
        cnt++;
    }
    if (h % 13 == 0) {
        static const uint16_t pair[4] = {0xD842, 0xDFB7, 0xD842, 0xDFB7};
        memcpy(out[cnt].t, pair, sizeof pair);
        out[cnt++].n = 4;
    }
    size_t m = 0;
    for (size_t i = 0; i < cnt; i++) {
        int dup = out[i].n > IME_COMMIT_MAX;
        for (size_t j = 0; j < m && !dup; j++) dup = same(out[j].t, out[j].n, out[i].t, out[i].n);
        if (!dup) out[m++] = out[i];
    }
    return m;
}

static size_t file_read(void *user, uint32_t off, void *buf, size_t len) {
    FILE *fp = (FILE *)user;
    if (len > IME_DICT_BLOCK_MAX) return 0;              /* the reader never asks for more */
    if (fseek(fp, (long)off, SEEK_SET) != 0) return 0;
    return fread(buf, 1, len, fp);
}

static void test_multiblock_dict(const char *dir) {
    static ime_dict d;
    static ime_cand_list l;
    char path[512], key[32];
    long cases = 0;
    snprintf(path, sizeof path, "%s/fixture_multi.imd", dir);
    FILE *fp = fopen(path, "rb");
    if (!fp || ime_dict_open(&d, file_read, fp) != 0 || d.nblocks < 10) {
        printf("FAIL many-block fixture %s (make test builds it)\n", path);
        total++;
        failures++;
        if (fp) fclose(fp);
        return;
    }
    /* every key of length 1..4, the long keys around the limit, and some misses */
    static const char *const extra[] = {
        "abcdefghabcdefghabcdefg", "abcdefghabcdefghabcdefgh", "abcdefghabcdefghabcdefgha",
        "hhhhhhhhhhhhhhhhhhhhhhh", "hhhhhhhhhhhhhhhhhhhhhhhh", "hhhhhhhhhhhhhhhhhhhhhhhhh",
        "z", "az", "abcz", "hhhhh", "aaaaa", "",
    };
    for (int pass = 0; pass < 2; pass++) {
        size_t total_keys = pass ? sizeof extra / sizeof extra[0] : 8 + 64 + 512 + 4096;
        for (size_t t = 0; t < total_keys; t++) {
            if (pass) strcpy(key, extra[t]);
            else {
                size_t len = t < 8 ? 1 : t < 72 ? 2 : t < 584 ? 3 : 4, x = t - (len == 1 ? 0 : len == 2 ? 8 : len == 3 ? 72 : 584);
                for (size_t i = len; i-- > 0; x /= 8) key[i] = (char)('a' + x % 8);
                key[len] = 0;
            }
            cand_t want[8];
            size_t kn = strlen(key);                     /* generated: 1..4 letters and the 23/24-letter keys */
            int listed = !strchr(key, 'z') && ((kn >= 1 && kn <= 4) || kn == 23 || kn == 24);
            size_t wn = listed ? expect_cands(key, want) : 0;
            uint16_t k16[32];
            for (size_t i = 0; i < kn; i++) k16[i] = (uint16_t)key[i];
            l.count = l.text_len = 0;
            size_t got = ime_dict_lookup(&d, k16, kn, (uint8_t)kn, &l);
            int ok = got == wn && l.count == wn;
            for (size_t i = 0; ok && i < wn; i++)
                ok = same(l.text + l.off[i], l.len[i], want[i].t, want[i].n) && l.consume[i] == kn;
            cases++;
            if (!ok && group_bad++ < 5) printf("FAIL many-block lookup \"%s\": %u candidates, want %u\n", key, (unsigned)got, (unsigned)wn);
        }
    }
    group_end("many-block dictionary: exact lookup of every key", cases);

    /* ime_candidates (pinyin reading of the same letters): whole key, then shorter
     * leading parts, each candidate once */
    cases = 0;
    for (size_t t = 0; t < 584; t++) {
        size_t len = t < 8 ? 1 : t < 72 ? 2 : t < 584 ? 3 : 4, x = t - (len == 1 ? 0 : len == 2 ? 8 : 72);
        for (size_t i = len; i-- > 0; x /= 8) key[i] = (char)('a' + x % 8);
        key[len] = 'h';                                   /* 2..4 letters ending in h */
        key[len + 1] = 0;
        ime_ctx c;
        ime_init(&c, IME_ZH_PINYIN);
        ime_attach_dict(&c, 0, &d);
        for (size_t i = 0; key[i]; i++) ime_key(&c, (uint32_t)key[i]);
        cand_t want[64], part[8];
        size_t wn = 0, kn = strlen(key);
        uint8_t consume[64];
        for (size_t n = kn; n >= 1; n--) {
            char pre[32];
            memcpy(pre, key, n);
            pre[n] = 0;
            size_t pn = expect_cands(pre, part);
            for (size_t i = 0; i < pn; i++) {
                int dup = 0;
                for (size_t j = 0; j < wn && !dup; j++) dup = same(want[j].t, want[j].n, part[i].t, part[i].n);
                if (!dup) { consume[wn] = (uint8_t)n; want[wn++] = part[i]; }
            }
        }
        size_t got = ime_candidates(&c, &l);
        int ok = got == wn;
        for (size_t i = 0; ok && i < wn; i++)
            ok = same(l.text + l.off[i], l.len[i], want[i].t, want[i].n) && l.consume[i] == consume[i];
        cases++;
        if (!ok && group_bad++ < 5) printf("FAIL many-block candidates \"%s\": %u, want %u\n", key, (unsigned)got, (unsigned)wn);
    }
    group_end("many-block dictionary: ime_candidates order", cases);
    fclose(fp);
}

int main(int argc, char **argv) {
    load_dicts(argc > 1 ? argv[1] : "build");
    test_2beol_model();
    test_cheonjiin_model();
    test_full_contract();
    test_multiblock_dict(argc > 1 ? argv[1] : "build");
    printf("%d/%d model groups passed\n", total - failures, total);
    return failures ? 1 : 0;
}
