/* Japanese kana input without romaji:
 *  - IME_JA_KANA:   50音表 / flick keyboards send kana directly; ゛ ゜ and
 *                   IME_KEY_JA_MODIFY (小゛゜) change the last kana.
 *  - IME_JA_TOGGLE: ケータイ入力 on a 12-key pad (あ→い→う… by repeated taps).
 * Both build a hiragana reading that ime_candidates() converts.
 */
#include "ime.h"
#include "ime_internal.h"

static uint16_t hira(uint16_t ch, int *kata) {
    *kata = ch >= 0x30A1 && ch <= 0x30F6;
    return *kata ? (uint16_t)(ch - 0x60) : ch;
}
static uint16_t unhira(uint16_t ch, int kata) {
    return (kata && ch >= 0x3041 && ch <= 0x3096) ? (uint16_t)(ch + 0x60) : ch;
}

/* variants of one hiragana: plain, small, dakuten, handakuten (0 = none) */
static int variants(uint16_t h, uint16_t v[3]) {
    v[0] = v[1] = v[2] = 0;
    static const uint16_t SMALL_A[] = {0x3042, 0x3044, 0x3046, 0x3048, 0x304A}; /* あいうえお */
    for (int i = 0; i < 5; i++)
        if (h == SMALL_A[i] || h == SMALL_A[i] - 1 || (i == 2 && h == 0x3094)) {
            v[0] = SMALL_A[i];
            v[1] = (uint16_t)(SMALL_A[i] - 1);
            if (i == 2) v[2] = 0x3094;                             /* ゔ */
            return i == 2 ? 3 : 2;
        }
    if (h >= 0x304B && h <= 0x3062) {                              /* か..ぢ */
        uint16_t b = (uint16_t)(h - ((h - 0x304B) & 1));
        v[0] = b; v[1] = (uint16_t)(b + 1);
        return 2;
    }
    if (h >= 0x3063 && h <= 0x3065) {                              /* っつづ */
        v[0] = 0x3064; v[1] = 0x3063; v[2] = 0x3065;
        return 3;
    }
    if (h >= 0x3066 && h <= 0x3069) {                              /* てでとど */
        uint16_t b = (uint16_t)(h - ((h - 0x3066) & 1));
        v[0] = b; v[1] = (uint16_t)(b + 1);
        return 2;
    }
    if (h >= 0x306F && h <= 0x307D) {                              /* は..ぽ */
        uint16_t b = (uint16_t)(h - (h - 0x306F) % 3);
        v[0] = b; v[1] = (uint16_t)(b + 1); v[2] = (uint16_t)(b + 2);
        return 3;
    }
    static const uint16_t SMALL_Y[][2] = {{0x3084, 0x3083}, {0x3086, 0x3085}, {0x3088, 0x3087}, {0x308F, 0x308E}};
    for (int i = 0; i < 4; i++)
        if (h == SMALL_Y[i][0] || h == SMALL_Y[i][1]) { v[0] = SMALL_Y[i][0]; v[1] = SMALL_Y[i][1]; return 2; }
    return 0;
}

uint16_t ja_modify(uint16_t ch, int step) {
    int kata;
    uint16_t h = hira(ch, &kata), v[3];
    int n = variants(h, v);
    if (!n) return 0;
    int i = 0;
    while (i < n && v[i] != h) i++;
    i = ((i + step) % n + n) % n;
    return unhira(v[i], kata);
}

uint16_t ja_dakuten(uint16_t ch, int handaku) {
    if (!handaku && ch >= 0x30EF && ch <= 0x30F2) return (uint16_t)(ch + 8);   /* ワヰヱヲ → ヷヸヹヺ */
    int kata;
    uint16_t h = hira(ch, &kata), v[3];
    int n = variants(h, v);
    if (!n) return 0;
    if (h >= 0x306F && h <= 0x307D) return unhira(v[handaku ? 2 : 1], kata);   /* はばぱ */
    if (handaku) return 0;
    if (h >= 0x304B && h <= 0x3069 && h != 0x3063 && h != 0x3064 && h != 0x3065) return unhira(v[1], kata);
    if (h >= 0x3063 && h <= 0x3065) return unhira(0x3065, kata);              /* づ */
    if (n == 3 && v[2] == 0x3094) return unhira(0x3094, kata);                 /* ゔ */
    return 0;
}

static int is_kana(uint32_t k) {
    return (k >= 0x3041 && k <= 0x3096) || (k >= 0x30A1 && k <= 0x30FA) || k == 0x30FC || k == 0x30FB ||
           k == 0x3001 || k == 0x3002 || k == 0x300C || k == 0x300D || k == 0xFF01 || k == 0xFF1F;
}

static ime_result modify_last(ime_ctx *c, uint32_t key) {
    if (!c->reading_len) return IME_IGNORED;
    uint16_t *last = &c->reading[c->reading_len - 1];
    uint16_t v = key == IME_KEY_JA_MODIFY ? ja_modify(*last, 1)
               : ja_dakuten(*last, key == 0x309C || key == 0x309A);
    if (!v || v == *last) return IME_IGNORED;
    *last = v;
    return IME_OK;
}

static ime_result push_result(ime_ctx *c, uint16_t ch) {
    uint8_t before = c->commit_len;
    reading_push(c, ch);
    return c->commit_len != before ? IME_COMMITTED : IME_OK;
}

ime_result jkana_key(ime_ctx *c, uint32_t key) {
    if (key == IME_KEY_JA_MODIFY || key == 0x309B || key == 0x309C || key == 0x3099 || key == 0x309A)
        return modify_last(c, key);
    if (key == IME_KEY_NEXT) return IME_OK;
    if (is_kana(key)) return push_result(c, (uint16_t)key);
    return reading_pass_key(c, key);
}

/* ケータイ pad: 1 あ 2 か 3 さ 4 た 5 な 6 は 7 ま 8 や 9 ら 0 わ, * 小゛゜, # 、。？！ */
static const uint16_t TOGGLE[12][11] = {
    {0x308F, 0x3092, 0x3093, 0x308E, 0x30FC, 0},                                  /* 0 わをんゎー */
    {0x3042, 0x3044, 0x3046, 0x3048, 0x304A, 0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0}, /* 1 あ… */
    {0x304B, 0x304D, 0x304F, 0x3051, 0x3053, 0},                                  /* 2 かきくけこ */
    {0x3055, 0x3057, 0x3059, 0x305B, 0x305D, 0},                                  /* 3 さしすせそ */
    {0x305F, 0x3061, 0x3064, 0x3066, 0x3068, 0x3063, 0},                          /* 4 たちつてとっ */
    {0x306A, 0x306B, 0x306C, 0x306D, 0x306E, 0},                                  /* 5 なにぬねの */
    {0x306F, 0x3072, 0x3075, 0x3078, 0x307B, 0},                                  /* 6 はひふへほ */
    {0x307E, 0x307F, 0x3080, 0x3081, 0x3082, 0},                                  /* 7 まみむめも */
    {0x3084, 0x3086, 0x3088, 0x3083, 0x3085, 0x3087, 0},                          /* 8 やゆよゃゅょ */
    {0x3089, 0x308A, 0x308B, 0x308C, 0x308D, 0},                                  /* 9 らりるれろ */
    {0x309B, 0x309C, 0},                                                          /* * (label: ゛゜) */
    {0x3001, 0x3002, 0xFF1F, 0xFF01, 0x30FB, 0},                                  /* # 、。？！・ */
};

const uint16_t *ime_ja_toggle_key_kana(int k) {
    return (k >= 0 && k < 12) ? TOGGLE[k] : 0;
}

static int tlen(const uint16_t *t) {
    int n = 0;
    while (n < 11 && t[n]) n++;
    return n;
}

ime_result jtoggle_key(ime_ctx *c, uint32_t key) {
    if (key == IME_KEY_NEXT) { c->tap_key = 0; return IME_OK; }
    if (key == IME_KEY_PAD_STAR || key == IME_KEY_JA_MODIFY) { c->tap_key = 0; return modify_last(c, IME_KEY_JA_MODIFY); }
    int tapping = c->tap_key && c->reading_len == c->tap_prev_len + 1;
    if (key == IME_KEY_TOGGLE_BACK) {
        if (!tapping) return IME_IGNORED;
        const uint16_t *t = TOGGLE[c->tap_key - 1];
        int n = tlen(t);
        c->tap_index = (uint8_t)((c->tap_index + n - 1) % n);
        c->reading[c->reading_len - 1] = t[c->tap_index];
        return IME_OK;
    }
    if (key >= IME_KEY_PAD(0) && key <= IME_KEY_PAD_HASH) {
        int k = (int)(key - IME_KEY_BASE);
        const uint16_t *t = TOGGLE[k];
        int n = tlen(t);
        if (tapping && c->tap_key == k + 1) {
            c->tap_index = (uint8_t)((c->tap_index + 1) % n);
            c->reading[c->reading_len - 1] = t[c->tap_index];
            return IME_OK;
        }
        ime_result r = IME_OK;
        uint8_t before = c->commit_len;
        reading_push(c, t[0]);
        if (c->commit_len != before) r = IME_COMMITTED;
        c->tap_key = (uint8_t)(k + 1);
        c->tap_index = 0;
        c->tap_prev_len = (uint8_t)(c->reading_len - 1);
        return r;
    }
    if (is_kana(key)) { c->tap_key = 0; return push_result(c, (uint16_t)key); }
    return reading_pass_key(c, key);
}
