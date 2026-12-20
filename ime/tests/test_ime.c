/* Table tests: feed keys, compare "committed + preedit" after the sequence.
 * In key strings, '\b' = backspace (when the IME ignores it, the test harness
 * deletes the last committed character like a real text field would).
 */
#include <stdio.h>
#include <string.h>
#include "ime.h"

static int failures, total;

static size_t utf8_decode(const char *s, uint32_t *out, size_t cap) {
    const unsigned char *p = (const unsigned char *)s;
    size_t n = 0;
    while (*p && n < cap) {
        uint32_t ch;
        if (*p < 0x80) ch = *p++;
        else if ((*p & 0xE0) == 0xC0) { ch = ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu); p += 2; }
        else { ch = ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3Fu); p += 3; }
        out[n++] = ch;
    }
    return n;
}

static void utf16_to_utf8(const uint16_t *s, size_t n, char *out) {
    for (size_t i = 0; i < n; i++) {
        uint32_t c = s[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && s[i + 1] >= 0xDC00 && s[i + 1] < 0xE000) {
            c = 0x10000 + ((c - 0xD800) << 10) + (s[++i] - 0xDC00);   /* surrogate pair */
            *out++ = (char)(0xF0 | (c >> 18));
            *out++ = (char)(0x80 | ((c >> 12) & 0x3F));
            *out++ = (char)(0x80 | ((c >> 6) & 0x3F));
            *out++ = (char)(0x80 | (c & 0x3F));
        } else if (c < 0x80) *out++ = (char)c;
        else if (c < 0x800) { *out++ = (char)(0xC0 | (c >> 6)); *out++ = (char)(0x80 | (c & 0x3F)); }
        else { *out++ = (char)(0xE0 | (c >> 12)); *out++ = (char)(0x80 | ((c >> 6) & 0x3F)); *out++ = (char)(0x80 | (c & 0x3F)); }
    }
    *out = 0;
}

/* test notation for 12-key pads: 0-9 * # = pad keys, '>' = IME_KEY_NEXT, '<' = IME_KEY_TOGGLE_BACK */
static uint32_t pad_key(uint32_t ch) {
    if (ch >= '0' && ch <= '9') return IME_KEY_PAD(ch - '0');
    if (ch == '*') return IME_KEY_PAD_STAR;
    if (ch == '#') return IME_KEY_PAD_HASH;
    if (ch == '>') return IME_KEY_NEXT;
    if (ch == '<') return IME_KEY_TOGGLE_BACK;
    return ch;
}

/* run keys; return committed text + current preedit (flush=0) or flushed text (flush=1) */
static void run(ime_mode mode, const char *keys, int flush, char *result) {
    ime_ctx c;
    ime_init(&c, mode);
    uint32_t k[256];
    uint16_t text[512];
    size_t tn = 0, n = utf8_decode(keys, k, 256);
    int pad = mode == IME_HANGUL_CHEONJIIN || mode == IME_JA_TOGGLE;
    for (size_t i = 0; i < n; i++) {
        if (pad) k[i] = pad_key(k[i]);
        if (mode == IME_JA_KANA && k[i] == '@') k[i] = IME_KEY_JA_MODIFY;
        ime_result r = k[i] == '\b' ? ime_backspace(&c) : ime_key(&c, k[i]);
        if (k[i] == '\b' && r == IME_IGNORED && tn > 0) tn--;
        tn += ime_take_commit(&c, text + tn, 512 - tn);
    }
    if (flush) ime_flush(&c);
    tn += ime_take_commit(&c, text + tn, 512 - tn);
    tn += ime_preedit(&c, text + tn, 512 - tn);
    utf16_to_utf8(text, tn, result);
}

static void check(ime_mode mode, const char *keys, int flush, const char *want) {
    char got[2048];
    run(mode, keys, flush, got);
    total++;
    if (strcmp(got, want) != 0) {
        failures++;
        printf("FAIL mode=%d keys=\"%s\" want=\"%s\" got=\"%s\"\n", mode, keys, want, got);
    }
}

#define H(keys, want) check(IME_HANGUL_2BEOL, keys, 1, want)
#define HP(keys, want) check(IME_HANGUL_2BEOL, keys, 0, want) /* no flush: shows preedit */
#define K(keys, want) check(IME_ROMAJI_HIRAGANA, keys, 1, want)
#define KK(keys, want) check(IME_ROMAJI_KATAKANA, keys, 1, want)

#define CJ(keys, want) check(IME_HANGUL_CHEONJIIN, keys, 1, want)
#define CJP(keys, want) check(IME_HANGUL_CHEONJIIN, keys, 0, want)
#define JT(keys, want) check(IME_JA_TOGGLE, keys, 1, want)
#define JKD(keys, want) check(IME_JA_KANA, keys, 1, want)
#define JR(keys, want) check(IME_JA_ROMAJI, keys, 1, want)
#define JRP(keys, want) check(IME_JA_ROMAJI, keys, 0, want)
#define RU(keys, want) check(IME_CYRILLIC_RU, keys, 1, want)
#define DK(keys, want) check(IME_LATIN_DEADKEY, keys, 1, want)
#define DKP(keys, want) check(IME_LATIN_DEADKEY, keys, 0, want)

static void expect(int ok, const char *what, const char *got) {
    total++;
    if (!ok) {
        failures++;
        printf("FAIL %s (got \"%s\")\n", what, got);
    }
}

/* ---- dictionary based conversion ---- */
static unsigned char dict_mem[4][4096];
static ime_dict dicts[4];
static int dicts_ok;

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

/* feed keys (no flush) into c; pad notation as in run() */
static void feed(ime_ctx *c, const char *keys) {
    uint32_t k[256];
    size_t n = utf8_decode(keys, k, 256);
    for (size_t i = 0; i < n; i++) {
        uint32_t key = k[i];
        if (c->mode == IME_JA_TOGGLE) key = pad_key(key);
        if (key == '\b') ime_backspace(c); else ime_key(c, key);
    }
}

/* candidates joined with '|' (first max of them) */
static void cands(ime_ctx *c, ime_cand_list *l, size_t max, char *out) {
    size_t n = ime_candidates(c, l);
    *out = 0;
    for (size_t i = 0; i < n && i < max; i++) {
        uint16_t t[64];
        char u8[256];
        size_t tn = ime_cand_get(l, i, t, 64);
        utf16_to_utf8(t, tn, u8);
        if (i) strcat(out, "|");
        strcat(out, u8);
    }
}

static ime_cand_list cl;

static void conv(ime_mode mode, int d0, int d1, const char *keys, size_t max, const char *want) {
    ime_ctx c;
    char got[2048], what[512];
    ime_init(&c, mode);
    if (d0 >= 0) ime_attach_dict(&c, 0, &dicts[d0]);
    if (d1 >= 0) ime_attach_dict(&c, 1, &dicts[d1]);
    feed(&c, keys);
    cands(&c, &cl, max, got);
    snprintf(what, sizeof(what), "conv mode=%d keys=\"%s\" want=\"%s\"", mode, keys, want);
    expect(strcmp(got, want) == 0, what, got);
}

/* select candidate `pick`, expect committed text and remaining preedit */
static void conv_select(ime_mode mode, int d0, const char *keys, size_t pick, const char *want_commit, const char *want_pre) {
    ime_ctx c;
    uint16_t t[128];
    char a[512], b[512], what[512];
    ime_init(&c, mode);
    if (d0 >= 0) ime_attach_dict(&c, 0, &dicts[d0]);
    feed(&c, keys);
    ime_take_commit(&c, t, 128);
    ime_candidates(&c, &cl);
    ime_cand_select(&c, &cl, pick);
    utf16_to_utf8(t, ime_take_commit(&c, t, 128), a);
    utf16_to_utf8(t, ime_preedit(&c, t, 128), b);
    snprintf(what, sizeof(what), "select mode=%d keys=\"%s\" #%u want=\"%s\"+\"%s\"", mode, keys, (unsigned)pick, want_commit, want_pre);
    expect(strcmp(a, want_commit) == 0 && strcmp(b, want_pre) == 0, what, a);
}

static void test_conversion(void) {
    if (!dicts_ok) { expect(0, "fixture dictionaries", ""); return; }
    /* Japanese: whole reading, then the kana forms, then leading segments */
    conv(IME_JA_ROMAJI, 0, -1, "nihongo", 9, "日本語|にほんご|ニホンゴ|日本|二本");
    conv(IME_JA_ROMAJI, 0, -1, "kanji", 9, "漢字|感じ|幹事|かんじ|カンジ");
    conv(IME_JA_ROMAJI, 0, -1, "kyou", 9, "今日|京|きょう|キョウ|木|気");
    conv(IME_JA_ROMAJI, 0, -1, "kan", 9, "かん|カン");              /* trailing n becomes ん before lookup */
    conv(IME_JA_ROMAJI, -1, -1, "sushi", 9, "すし|スシ");           /* no dictionary: kana only */
    conv(IME_JA_ROMAJI, 0, -1, "nagai", 9, "長い|ながい|ナガイ");    /* >32 units: would not fit the commit buffer */
    conv(IME_JA_ROMAJI, 0, -1, "jugemu", 9, "寿限無寿限無寿限無寿限無寿限無寿限無寿限無寿限無寿限無寿限無五劫|𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷𠮷|じゅげむ|ジュゲム"); /* 32 units (also 16 surrogate pairs) fit, 33/34 do not */
    conv(IME_JA_KANA, 0, -1, "カンジ", 3, "漢字|感じ|幹事");          /* katakana reading looks up as hiragana */
    conv(IME_JA_TOGGLE, 0, -1, "2>2", 9, "かか|カカ");
    conv_select(IME_JA_ROMAJI, 0, "watashihagakusei", 2, "私", "はがくせい");
    conv_select(IME_JA_ROMAJI, 0, "gakusei", 0, "学生", "");
    conv_select(IME_JA_KANA, 0, "きょうは", 2, "今日", "は");
    /* Chinese pinyin: whole, abbreviation dictionary, leading syllables */
    conv(IME_ZH_PINYIN, 1, 2, "nihao", 9, "你好|你|呢|尼");
    conv(IME_ZH_PINYIN, 1, 2, "xian", 9, "先|西安|现|西|系");
    conv(IME_ZH_PINYIN, 1, 2, "xi'an", 9, "先|西安|现|西|系");
    conv(IME_ZH_PINYIN, 1, 2, "nh", 9, "你好");
    conv(IME_ZH_PINYIN, 1, 2, "zg", 9, "中国");
    conv(IME_ZH_PINYIN, 1, 2, "ZhongGuo", 2, "中国|中");
    conv(IME_ZH_PINYIN, 1, -1, "nh", 9, "");                         /* no abbreviation dict attached */
    conv_select(IME_ZH_PINYIN, 1, "xi'an", 3, "西", "an");
    conv_select(IME_ZH_PINYIN, 1, "nihaoma", 1, "你", "haoma");
    /* zhuyin: Daqian ASCII keys su3cl3 = ㄋㄧˇㄏㄠˇ, tones ignored by the lookup */
    conv(IME_ZH_ZHUYIN, 1, -1, "su3cl3", 9, "你好|你|尼");
    conv(IME_ZH_ZHUYIN, 1, -1, "ㄋㄧㄏㄠ", 1, "你好");
    conv_select(IME_ZH_ZHUYIN, 1, "su3cl3", 1, "你", "ㄏㄠˇ");
    /* Cangjie / Quick */
    conv(IME_ZH_CANGJIE, 3, -1, "ab", 9, "明|朋");
    conv(IME_ZH_CANGJIE, 3, -1, "日月", 9, "明|朋");
    conv(IME_ZH_CANGJIE, 3, -1, "wirm", 9, "國");
    conv(IME_ZH_CANGJIE, 3, -1, "wir", 9, "");
    conv(IME_ZH_QUICK, 3, -1, "abc", 9, "明|朋");                    /* third code ignored */
    conv_select(IME_ZH_CANGJIE, 3, "onf", 0, "你", "");
}

static void test_dict_api(const char *dir) {
    char path[512], got[256] = "";
    snprintf(path, sizeof(path), "%s/fixture_ja.imd", dir);
    FILE *fp = fopen(path, "rb");
    ime_dict d;
    expect(fp && ime_dict_open_stdio(&d, fp) == 0, "open stdio dict", "");
    if (fp) {
        uint16_t key[3] = {0x304B, 0x3093, 0x3058};   /* かんじ */
        cl.count = cl.text_len = 0;
        size_t n = ime_dict_lookup(&d, key, 3, 3, &cl);
        uint16_t t[16];
        utf16_to_utf8(t, ime_cand_get(&cl, 0, t, 16), got);
        expect(n == 3 && strcmp(got, "漢字") == 0, "stdio lookup kanji", got);
        uint16_t miss[2] = {0x3042, 0x3042};
        expect(ime_dict_lookup(&d, miss, 2, 2, &cl) == 0, "lookup miss", "");
        fclose(fp);
    }
    static const unsigned char junk[64] = {'N', 'O', 'P', 'E'};
    expect(ime_dict_open_memory(&d, junk, sizeof(junk)) != 0, "reject bad dict", "");

    /* damaged block count: index_off + b * 32 must not wrap around, and the whole
     * index must be in the file (before, open said ok and lookups read other bytes
     * as index records) */
    {
        static unsigned char hdr[24 + 2 + 32];
        memcpy(hdr, "IMD1", 4);
        hdr[4] = 1;
        hdr[12] = 26;                                /* index_off */
        hdr[20] = 1;                                 /* alphabet: a */
        hdr[24] = 'a';
        hdr[8] = 1;                                  /* 1 block: the index fits */
        expect(ime_dict_open_memory(&d, hdr, sizeof hdr) == 0, "open one-block index", "");
        hdr[8] = 2;                                  /* 2 blocks: second record missing */
        expect(ime_dict_open_memory(&d, hdr, sizeof hdr) < 0, "reject truncated index", "");
        hdr[8] = 0; hdr[11] = 0x10;                  /* 0x10000000 blocks: 32 x count wraps to 0 */
        expect(ime_dict_open_memory(&d, hdr, sizeof hdr) < 0, "reject wrapping block count", "");
        hdr[11] = 0; hdr[8] = 0;
        expect(ime_dict_open_memory(&d, hdr, sizeof hdr) < 0, "reject zero blocks", "");
    }

    /* damaged block: the second entry claims 255 shared + 255 new key bytes,
     * more than any key can hold.  The lookup must stop, not write past its buffer
     * (run under -fsanitize=address to see the old overflow). */
    {
        static unsigned char bad[24 + 4 + 32 + 520];
        unsigned char *h = bad, *blk = bad + 24 + 4 + 32;
        size_t bl = 0;
        memcpy(h, "IMD1", 4);
        h[4] = 1;                                    /* version */
        h[8] = 1;                                    /* nblocks */
        h[12] = 24 + 4;                              /* index_off */
        h[20] = 2;                                   /* alphabet: a b */
        h[24] = 'a';
        h[26] = 'b';
        unsigned char *rec = bad + 24 + 4;
        rec[0] = (unsigned char)(24 + 4 + 32);       /* block offset */
        blk[bl++] = 0; blk[bl++] = 255;              /* entry 1: "a" x 255 */
        memset(blk + bl, 1, 255); bl += 255;
        blk[bl++] = 0;                               /* no candidates */
        blk[bl++] = 255; blk[bl++] = 255;            /* entry 2: 255 shared + 255 more */
        memset(blk + bl, 1, 255); bl += 255;
        blk[bl++] = 0;
        rec[4] = (unsigned char)(bl & 0xFF);
        rec[5] = (unsigned char)(bl >> 8);
        ime_dict bd;
        ime_cand_list bl_out;
        bl_out.count = bl_out.text_len = 0;
        uint16_t b = 'b';
        expect(ime_dict_open_memory(&bd, bad, sizeof bad) == 0, "open damaged dict", "");
        expect(ime_dict_lookup(&bd, &b, 1, 1, &bl_out) == 0, "damaged block: lookup stops", "");
    }
}

/* special keys (> U+FFFF) in modes that do not use them: end the composition,
 * never commit a stray character */
static void special_key(ime_mode mode, const char *keys, uint32_t key, ime_result want_r, const char *want) {
    ime_ctx c;
    uint32_t k[64];
    uint16_t text[128];
    char got[512], what[96];
    size_t n = utf8_decode(keys, k, 64), tn = 0;
    ime_init(&c, mode);
    for (size_t i = 0; i < n; i++) ime_key(&c, k[i]);
    ime_result r = ime_key(&c, key);
    tn = ime_take_commit(&c, text, 128);
    tn += ime_preedit(&c, text + tn, 128 - tn);
    utf16_to_utf8(text, tn, got);
    snprintf(what, sizeof what, "special key %#x mode=%d after \"%s\" (r=%d)", (unsigned)key, mode, keys, r);
    expect(r == want_r && strcmp(got, want) == 0, what, got);
}

static void test_special_keys(void) {
    special_key(IME_HANGUL_2BEOL, "ㄱㅏ", IME_KEY_NEXT, IME_COMMITTED, "가");
    special_key(IME_HANGUL_2BEOL, "ㄱㅏ", IME_KEY_PAD(4), IME_COMMITTED, "가");
    special_key(IME_HANGUL_2BEOL, "ㄱㅏ", IME_KEY_JA_MODIFY, IME_COMMITTED, "가");
    special_key(IME_HANGUL_2BEOL, "ㅎㅏㄴ", IME_KEY_TOGGLE_BACK, IME_COMMITTED, "한");
    special_key(IME_HANGUL_2BEOL, "", IME_KEY_NEXT, IME_IGNORED, "");
    special_key(IME_ROMAJI_HIRAGANA, "kak", IME_KEY_NEXT, IME_COMMITTED, "かk");
    special_key(IME_ROMAJI_HIRAGANA, "", IME_KEY_NEXT, IME_IGNORED, "");
}

/* IME_KEY_NEXT (multi-tap timer / → key) in romaji and Chinese reading modes:
 * nothing is committed, the reading and pending romaji stay for conversion.
 * Enter (the 3DS keyboard's key_Ent: ime_composing, then ime_flush) still commits it. */
static void next_keeps_reading(ime_mode mode, const char *keys, const char *want_pre, const char *want_flush) {
    ime_ctx c;
    uint32_t k[64];
    uint16_t t[128];
    char a[512], b[512], what[96];
    size_t n = utf8_decode(keys, k, 64);
    ime_init(&c, mode);
    for (size_t i = 0; i < n; i++) ime_key(&c, k[i]);
    ime_result r = ime_key(&c, IME_KEY_NEXT);
    utf16_to_utf8(t, ime_take_commit(&c, t, 128), a);
    utf16_to_utf8(t, ime_preedit(&c, t, 128), b);
    snprintf(what, sizeof what, "NEXT keeps the reading mode=%d \"%s\"", mode, keys);
    expect(r == IME_OK && a[0] == 0 && strcmp(b, want_pre) == 0, what, a[0] ? a : b);
    int comp = ime_composing(&c);
    ime_flush(&c);
    utf16_to_utf8(t, ime_take_commit(&c, t, 128), a);
    snprintf(what, sizeof what, "Enter after NEXT commits the reading mode=%d \"%s\"", mode, keys);
    expect(comp && strcmp(a, want_flush) == 0 && !ime_composing(&c), what, a);
}

static void test_reading_next_key(void) {
    next_keeps_reading(IME_JA_ROMAJI, "kanji", "かんじ", "かんじ");
    next_keeps_reading(IME_JA_ROMAJI, "kak", "かk", "かk");
    next_keeps_reading(IME_ZH_PINYIN, "nihao", "nihao", "nihao");
    next_keeps_reading(IME_ZH_CANGJIE, "ab", "日月", "ab");   /* flush commits the codes (as before) */
    next_keeps_reading(IME_JA_KANA, "かな", "かな", "かな");   /* already so */
}

static void test_misc(void) {
    uint16_t v[40];
    char got[160];
    size_t n = ime_accent_variants('e', v, 32);
    utf16_to_utf8(v, n > 4 ? 4 : n, got);
    expect(strcmp(got, "èéêë") == 0, "accent variants e", got);
    n = ime_accent_variants('s', v, 32);
    utf16_to_utf8(v, n, got);
    expect(strstr(got, "ß") && strstr(got, "š") && strstr(got, "ś"), "accent variants s", got);
    n = ime_accent_variants(0x0435, v, 32);   /* е → ё */
    utf16_to_utf8(v, n, got);
    expect(strcmp(got, "ё") == 0, "accent variants cyrillic e", got);
    expect(ime_accent_variants('1', v, 32) == 0, "no variants for digits", "");
    expect(ime_dead_compose(0x02C7, 's') == 0x0161, "dead compose caron s", "");
    expect(ime_dead_compose('\'', 'E') == 0x00C9, "dead compose acute E", "");
    expect(ime_dead_compose('\'', 'q') == 0, "dead compose none", "");
    /* labels for drawing pads */
    ime_ctx c;
    ime_init(&c, IME_HANGUL_CHEONJIIN);
    const uint16_t *k4 = ime_keypad_key_jamo(&c, 4);
    expect(k4 && k4[0] == 0x3131 && k4[1] == 0x314B && k4[2] == 0x3132, "cheonjiin key 4 label", "");
    const uint16_t *j1 = ime_ja_toggle_key_kana(1);
    expect(j1 && j1[0] == 0x3042 && j1[1] == 0x3044, "toggle key 1 label", "");
    /* set_mode keeps dictionaries; composing flag */
    ime_init(&c, IME_JA_ROMAJI);
    ime_attach_dict(&c, 0, &dicts[0]);
    ime_key(&c, 'k');
    expect(ime_composing(&c), "composing", "");
    ime_set_mode(&c, IME_ZH_PINYIN);
    expect(c.dict[0] == &dicts[0] && !ime_composing(&c), "set_mode keeps dict", "");
    /* 천지인 key-cap labels: two jamo, no double consonants; the cycle keeps ㄲ */
    ime_init(&c, IME_HANGUL_CHEONJIIN);
    const uint16_t *lb = ime_keypad_key_label(&c, 4), *cy = ime_keypad_key_jamo(&c, 4);
    expect(lb && lb[0] == 0x3131 && lb[1] == 0x314B && lb[2] == 0, "label ㄱㅋ", "");
    expect(cy && cy[2] == 0x3132, "cycle ㄱㅋㄲ", "");
    lb = ime_keypad_key_label(&c, 0);
    expect(lb && lb[0] == 0x3147 && lb[1] == 0x3141 && lb[2] == 0, "label ㅇㅁ", "");
    lb = ime_keypad_key_label(&c, 1);
    expect(lb && lb[0] == 0x3163 && lb[1] == 0, "label ㅣ", "");
    lb = ime_keypad_key_label(&c, 10);
    expect(lb && lb[0] == 0, "label *", "");
    for (int k = 0; k < 12; k++)
        for (lb = ime_keypad_key_label(&c, k); *lb; lb++)
            expect(*lb != 0x3132 && *lb != 0x3138 && *lb != 0x3143 && *lb != 0x3146 && *lb != 0x3149, "no double in label", "");
    ime_init(&c, IME_HANGUL_2BEOL);
    expect(ime_keypad_key_label(&c, 4) == NULL, "label outside 천지인", "");
    /* a reading longer than IME_READING_MAX is handed over unconverted */
    ime_init(&c, IME_JA_KANA);
    for (int i = 0; i < IME_READING_MAX + 3; i++) ime_key(&c, 0x3042);
    n = ime_take_commit(&c, v, 40);
    expect(n == IME_READING_MAX && c.reading_len == 3, "reading overflow", "");
}

/* random key storm: no crash, buffers stay in bounds */
/* IME_FULL contract: start with a full commit buffer, take only when a key returns
 * IME_FULL and then send the same key again; nothing may be lost or doubled.
 * '=' selects the first conversion candidate. */
static void check_full(ime_mode mode, int dict, const char *keys, const char *want) {
    ime_ctx c;
    ime_init(&c, mode);
    if (dict >= 0 && dicts_ok) ime_attach_dict(&c, 0, &dicts[dict]);
    for (int i = 0; i < IME_COMMIT_MAX; i++) c.commit[i] = '#';
    c.commit_len = IME_COMMIT_MAX;
    uint32_t k[256];
    uint16_t text[512];
    size_t tn = 0, n = utf8_decode(keys, k, 256);
    int pad = mode == IME_HANGUL_CHEONJIIN || mode == IME_JA_TOGGLE, stuck = 0;
    for (size_t i = 0; i < n; i++) {
        uint32_t key = pad ? pad_key(k[i]) : k[i];
        ime_result r = key == '=' ? (ime_candidates(&c, &cl) ? ime_cand_select(&c, &cl, 0) : IME_IGNORED)
                                : ime_key(&c, key);
        if (r == IME_FULL) {
            size_t got = ime_take_commit(&c, text + tn, 512 - tn);
            tn += got;
            if (!got) stuck = 1;
            i--;                                   /* send the same key again */
        }
        if (stuck) break;
    }
    tn += ime_take_commit(&c, text + tn, 512 - tn);
    ime_flush(&c);
    tn += ime_take_commit(&c, text + tn, 512 - tn);
    char got[2048];
    size_t skip = 0;
    while (skip < tn && skip < IME_COMMIT_MAX && text[skip] == '#') skip++;
    utf16_to_utf8(text + skip, tn - skip, got);
    total++;
    if (stuck || skip != IME_COMMIT_MAX || strcmp(got, want) != 0) {
        failures++;
        printf("FAIL full-buffer mode=%d keys=\"%s\" want=\"%s\" got=\"%s\"%s\n", mode, keys, want, got,
               stuck ? " (FULL with nothing to take)" : "");
    }
}

/* ime_candidates with a full reading (32) and romaji still pending: the romaji
 * stays pending, the reading is converted, and nothing is pushed out or lost. */
static void test_candidates_full_reading(void) {
    ime_ctx c;
    uint16_t t[128];
    char a[512], b[512];
    ime_init(&c, IME_JA_ROMAJI);
    ime_key(&c, '1');                                   /* text the app has not taken yet */
    for (int i = 0; i < IME_READING_MAX; i++) ime_key(&c, 'a');
    ime_key(&c, 'k');
    size_t n = ime_candidates(&c, &cl);
    utf16_to_utf8(t, ime_take_commit(&c, t, 128), a);
    expect(n >= 2 && strcmp(a, "1") == 0, "candidates on a full reading commit nothing", a);
    utf16_to_utf8(t, ime_preedit(&c, t, 128), b);
    expect(strlen(b) == IME_READING_MAX * 3 + 1 && b[strlen(b) - 1] == 'k', "full reading and romaji stay", b);
    ime_cand_select(&c, &cl, 0);                        /* あ×32 */
    utf16_to_utf8(t, ime_take_commit(&c, t, 128), a);
    utf16_to_utf8(t, ime_preedit(&c, t, 128), b);
    expect(strlen(a) == IME_READING_MAX * 3 && strcmp(b, "k") == 0, "select the reading, romaji left", b);

    /* 31 + "ky": the flush would fill the reading mid-way; keep both romaji */
    ime_init(&c, IME_JA_ROMAJI);
    ime_key(&c, '1');
    for (int i = 0; i < IME_READING_MAX - 1; i++) ime_key(&c, 'a');
    ime_key(&c, 'k');
    ime_key(&c, 'y');
    n = ime_candidates(&c, &cl);
    utf16_to_utf8(t, ime_take_commit(&c, t, 128), a);
    utf16_to_utf8(t, ime_preedit(&c, t, 128), b);
    expect(n >= 2 && strcmp(a, "1") == 0 && strlen(b) == (IME_READING_MAX - 1) * 3 + 2 &&
           strcmp(b + strlen(b) - 2, "ky") == 0, "31 + ky: nothing pushed out", b);
}

static void test_commit_full(void) {
    check_full(IME_HANGUL_2BEOL, -1, "ㄱㅏㄷㄷㅏ", "갇다");
    check_full(IME_HANGUL_2BEOL, -1, "ㅎㅏㄴㄱㅡㄹ!", "한글!");
    check_full(IME_HANGUL_CHEONJIIN, -1, "412!", "가!");
    check_full(IME_ROMAJI_HIRAGANA, -1, "kann", "かん");
    check_full(IME_JA_ROMAJI, -1, "kanji!", "かんじ!");
    check_full(IME_LATIN_DEADKEY, -1, "'e'x", "é'x");
    check_full(IME_CYRILLIC_RU, -1, "ghbdtn", "привет");
    check_full(IME_LATIN, -1, "abc", "abc");
    if (dicts_ok) check_full(IME_JA_ROMAJI, 0, "kanji=", "漢字");
}

/* ime_flush / ime_set_mode under the same contract: on IME_FULL take, then call
 * again.  pad = how many '#' fill the commit buffer first (0 = empty buffer).
 * to = mode for ime_set_mode, or -1 for ime_flush. */
static void check_flush_full(ime_mode mode, int pad, const char *keys, int to, const char *want) {
    ime_ctx c;
    ime_init(&c, mode);
    uint32_t k[256];
    uint16_t text[512];
    size_t tn = 0, n = utf8_decode(keys, k, 256);
    int padmode = mode == IME_HANGUL_CHEONJIIN || mode == IME_JA_TOGGLE, tries = 0, fulls = 0;
    for (size_t i = 0; i < n; i++) {
        ime_key(&c, padmode ? pad_key(k[i]) : k[i]);
        tn += ime_take_commit(&c, text + tn, 512 - tn);
    }
    for (int i = 0; i < pad; i++) c.commit[c.commit_len++] = '#';
    ime_result r;
    for (;;) {
        r = to < 0 ? ime_flush(&c) : ime_set_mode(&c, (ime_mode)to);
        if (r != IME_FULL || ++tries > 4) break;
        fulls++;
        if (to >= 0 && c.mode != mode) break;      /* FULL must leave the mode alone */
        tn += ime_take_commit(&c, text + tn, 512 - tn);
    }
    tn += ime_take_commit(&c, text + tn, 512 - tn);
    char got[2048];
    size_t hashes = 0, m = 0;
    for (size_t i = 0; i < tn; i++) {           /* drop the filler, keep the order of the rest */
        if (text[i] == '#') hashes++;
        else text[m++] = text[i];
    }
    utf16_to_utf8(text, m, got);
    int ok = r != IME_FULL && hashes == (size_t)pad && strcmp(got, want) == 0 && !ime_composing(&c) &&
             (pad < IME_COMMIT_MAX || !*want || fulls > 0) && (to < 0 || c.mode == (ime_mode)to);
    total++;
    if (!ok) {
        failures++;
        printf("FAIL flush-full mode=%d pad=%d keys=\"%s\" to=%d want=\"%s\" got=\"%s\" r=%d fulls=%d mode=%d\n",
               mode, pad, keys, to, want, got, r, fulls, c.mode);
    }
}

static void test_flush_full(void) {
    char a32[33];
    check_flush_full(IME_HANGUL_2BEOL, IME_COMMIT_MAX, "ㄱㅏ", -1, "가");
    check_flush_full(IME_HANGUL_2BEOL, IME_COMMIT_MAX - 1, "ㄱㅏ", -1, "가");
    check_flush_full(IME_HANGUL_CHEONJIIN, IME_COMMIT_MAX, "412", -1, "가");
    check_flush_full(IME_ROMAJI_HIRAGANA, IME_COMMIT_MAX, "kan", -1, "かん");
    check_flush_full(IME_ROMAJI_HIRAGANA, IME_COMMIT_MAX - 1, "kan", -1, "かん");
    check_flush_full(IME_JA_ROMAJI, IME_COMMIT_MAX, "kanji", -1, "かんじ");
    check_flush_full(IME_JA_TOGGLE, IME_COMMIT_MAX, "12", -1, "あか");
    check_flush_full(IME_LATIN_DEADKEY, IME_COMMIT_MAX, "'", -1, "'");
    check_flush_full(IME_ZH_PINYIN, IME_COMMIT_MAX, "nihao", -1, "nihao");
    check_flush_full(IME_HANGUL_2BEOL, IME_COMMIT_MAX, "ㄱㅏ", IME_JA_ROMAJI, "가");
    check_flush_full(IME_JA_ROMAJI, IME_COMMIT_MAX, "kanji", IME_HANGUL_2BEOL, "かんじ");
    check_flush_full(IME_HANGUL_2BEOL, IME_COMMIT_MAX, "", IME_JA_ROMAJI, "");  /* nothing composing */
    check_flush_full(IME_HANGUL_2BEOL, 0, "ㄱㅏ", IME_JA_ROMAJI, "가");
    /* empty buffer, reading 32 + romaji: more than the buffer holds in one flush */
    memset(a32, 'a', 32);
    a32[32] = 0;
    {
        char keys[40], w[200] = "";
        snprintf(keys, sizeof keys, "%sk", a32);
        for (int i = 0; i < 32; i++) strcat(w, "あ");
        strcat(w, "k");
        check_flush_full(IME_JA_ROMAJI, 0, keys, -1, w);
        snprintf(keys, sizeof keys, "%.31sky", a32);
        w[0] = 0;
        for (int i = 0; i < 31; i++) strcat(w, "あ");
        strcat(w, "ky");
        check_flush_full(IME_JA_ROMAJI, 0, keys, -1, w);
    }

    /* a non-reading key after reading 32 + romaji, empty buffer: FULL, take, same key again */
    {
        ime_ctx c;
        uint16_t t[256];
        size_t n = 0;
        ime_result r;
        int tries = 0;
        ime_init(&c, IME_JA_ROMAJI);
        for (int i = 0; i < 32; i++) ime_key(&c, 'a');
        ime_key(&c, 'k');
        while ((r = ime_key(&c, '!')) == IME_FULL && tries++ < 4) n += ime_take_commit(&c, t + n, 256 - n);
        n += ime_take_commit(&c, t + n, 256 - n);
        total++;
        if (r == IME_FULL || n != 34 || t[31] != 0x3042 || t[32] != 'k' || t[33] != '!') {
            failures++;
            printf("FAIL ja-romaji pass key after a full reading: %u units\n", (unsigned)n);
        }
    }

    /* a reading of exactly 32 units and the key that ends it are 33 units: even a
     * caller that takes after every key gets IME_FULL once (the reading is in the
     * buffer, the key is not), then the same key again goes through */
    {
        static const ime_mode m[3] = {IME_JA_KANA, IME_ZH_PINYIN, IME_JA_TOGGLE};
        static const uint32_t fill[3] = {0x3042, 'a', 0};
        for (int i = 0; i < 3; i++) {
            ime_ctx c;
            uint16_t t[64];
            ime_init(&c, m[i]);
            for (int j = 0; j < 32; j++) {
                ime_key(&c, fill[i] ? fill[i] : IME_KEY_PAD(1));
                if (!fill[i]) ime_key(&c, IME_KEY_NEXT);
                ime_take_commit(&c, t, 64);
            }
            ime_result r1 = ime_key(&c, '!');
            size_t n1 = ime_take_commit(&c, t, 64);
            ime_result r2 = ime_key(&c, '!');
            size_t n2 = ime_take_commit(&c, t, 64);
            total++;
            if (r1 != IME_FULL || n1 != 32 || r2 != IME_COMMITTED || n2 != 1 || t[0] != '!' || ime_composing(&c)) {
                failures++;
                printf("FAIL mode=%d reading 32 + '!': r=%d,%d units=%u,%u\n", m[i], r1, r2, (unsigned)n1, (unsigned)n2);
            }
        }
    }

    /* return values */
    ime_ctx c;
    uint16_t t[64];
    ime_init(&c, IME_HANGUL_2BEOL);
    total++;
    if (ime_flush(&c) != IME_IGNORED) { failures++; printf("FAIL flush with nothing composing != IGNORED\n"); }
    ime_key(&c, 0x3131);
    total++;
    if (ime_flush(&c) != IME_COMMITTED || ime_take_commit(&c, t, 64) != 1) {
        failures++;
        printf("FAIL flush of one jamo != COMMITTED\n");
    }
    total++;
    if (ime_set_mode(&c, IME_JA_ROMAJI) != IME_OK || c.mode != IME_JA_ROMAJI) {
        failures++;
        printf("FAIL set_mode with nothing composing != OK\n");
    }
}

/* 천지인 with jamo sent directly (touch UI) must read like 두벌식: a double final
 * (ㄳ ㄺ …) splits before a vowel, and one typed alone is not repeated. */
static void test_cheonjiin_direct_compound(void) {
    CJ("ㄱㅏㄳㅏㄴ", "각산");
    CJ("ㄴㅏㄺㅏㄴㄱㅏ", "날간가");
    CJ("ㅂㅏㅄㅓㄹ", "밥설");
    CJ("ㅢㄺㅓ", "ㅢㄺㅓ");
    CJ("ㄳㅏㄴ", "ㄳㅏㄴ");
    /* same keys, 두벌식 and 천지인 (no two vowels in a row: 천지인 merges some, e.g. ㅏ+ㅣ=ㅐ) */
    uint32_t seed = 12345;
    int bad = 0;
    for (int t = 0; t < 3000; t++) {
        char keys[24 * 3 + 1], a[512], b[512];
        size_t kn = 0;
        int n = 1 + (int)((seed = seed * 1103515245u + 12345u) >> 16) % 20, prev_vowel = 0;
        for (int i = 0; i < n; i++) {
            uint32_t ch;
            do ch = 0x3131 + ((seed = seed * 1103515245u + 12345u) >> 16) % (0x3163 - 0x3131 + 1);
            while (prev_vowel && ch >= 0x314F);
            prev_vowel = ch >= 0x314F;
            keys[kn++] = (char)(0xE0 | (ch >> 12));
            keys[kn++] = (char)(0x80 | ((ch >> 6) & 0x3F));
            keys[kn++] = (char)(0x80 | (ch & 0x3F));
        }
        keys[kn] = 0;
        run(IME_HANGUL_2BEOL, keys, 1, a);
        run(IME_HANGUL_CHEONJIIN, keys, 1, b);
        if (strcmp(a, b) != 0 && bad++ == 0) printf("  keys \"%s\": 2beol \"%s\" cheonjiin \"%s\"\n", keys, a, b);
    }
    expect(bad == 0, "cheonjiin direct jamo reads like 2beol", bad ? "mismatch" : "");
}

static void test_fuzz(void) {
    static const ime_mode modes[] = {IME_HANGUL_CHEONJIIN, IME_JA_KANA, IME_JA_TOGGLE,
                                     IME_JA_ROMAJI, IME_ZH_PINYIN, IME_ZH_ZHUYIN, IME_ZH_CANGJIE, IME_ZH_QUICK,
                                     IME_CYRILLIC_RU, IME_LATIN_DEADKEY, IME_HANGUL_2BEOL};
    static const char punct[] = "'`^\"~ ,.-";
    uint32_t seed = 12345;
    int bad = 0;
    for (unsigned m = 0; m < sizeof(modes) / sizeof(modes[0]); m++) {
        ime_ctx c;
        ime_init(&c, modes[m]);
        int d = (modes[m] == IME_ZH_CANGJIE || modes[m] == IME_ZH_QUICK) ? 3 : modes[m] >= IME_ZH_PINYIN ? 1 : 0;
        ime_attach_dict(&c, 0, &dicts[d]);
        ime_attach_dict(&c, 1, &dicts[2]);
        for (int i = 0; i < 20000; i++) {
            seed = seed * 1103515245u + 12345u;
            uint32_t r = (seed >> 8) % 100, key, x = seed >> 20;
            if (r < 30) key = IME_KEY_PAD(x % 12);
            else if (r < 45) key = 'a' + x % 26;
            else if (r < 55) key = 0x3131 + x % 51;
            else if (r < 65) key = 0x3041 + x % 90;
            else if (r < 70) key = 0x3105 + x % 37;
            else if (r < 75) key = (unsigned char)punct[x % 9];
            else if (r < 80) key = IME_KEY_NEXT + x % 3;
            else if (r < 88) key = '\b';
            else if (r < 92) key = 0;
            else key = 0x309B + x % 2;
            if (key == '\b') ime_backspace(&c);
            else if (key == 0) {
                if (ime_candidates(&c, &cl)) ime_cand_select(&c, &cl, (seed >> 4) % cl.count);
            } else ime_key(&c, key);
            uint16_t t[IME_PREEDIT_MAX];
            if (ime_preedit(&c, t, IME_PREEDIT_MAX) > IME_PREEDIT_MAX || c.commit_len > IME_COMMIT_MAX ||
                c.reading_len > IME_READING_MAX || c.seq_len > IME_SEQ_MAX) bad++;
            if ((seed >> 12) % 3 == 0) ime_take_commit(&c, t, IME_PREEDIT_MAX);
        }
    }
    expect(bad == 0, "fuzz bounds", "");
}

int main(int argc, char **argv) {
    load_dicts(argc > 1 ? argv[1] : "build");

    /* --- basic syllables --- */
    H("ㅎㅏㄴㄱㅡㄹ", "한글");
    H("ㄱㅏ", "가");
    H("ㄱ", "ㄱ");
    H("ㅏ", "ㅏ");
    H("ㅏㅏ", "ㅏㅏ");
    H("ㄱㄱ", "ㄱㄱ");
    H("ㄲㅏㄱ", "깍");
    H("ㅇㅏㄴㄴㅕㅇㅎㅏㅅㅔㅇㅛ", "안녕하세요");
    H("ㄷㅐㅎㅏㄴㅁㅣㄴㄱㅜㄱ", "대한민국");
    /* --- final consonant moves to next syllable --- */
    H("ㄱㅏㄱㅏ", "가가");
    H("ㅎㅏㄴㄱㅡ", "한그");
    H("ㅇㅓㅂㅅㅓ", "업서");
    /* --- compound finals and their split --- */
    H("ㄷㅏㄹㄱ", "닭");
    H("ㄷㅏㄹㄱㅇㅣ", "닭이");
    H("ㄷㅏㄹㄱㅏ", "달가");
    H("ㅇㅓㅂㅅㄷㅏ", "없다");
    H("ㅇㅓㅂㅅㅓ", "업서");
    H("ㄱㅗㅐㄴㅊㅏㄴㅎㄷㅏ", "괜찮다");
    H("ㅇㅏㄴㅈㅏ", "안자");
    H("ㅇㅏㄴㅈ", "앉");
    H("ㅁㅏㄴㅎㅇㅣ", "많이");
    H("ㅅㅏㄹㅁ", "삶");
    H("ㄴㅓㄹㅂ", "넓");
    H("ㅇㅗㄹㅅ", "옰");
    H("ㅎㅏㄹㅌ", "핥");
    H("ㅇㅡㄹㅍ", "읊");
    H("ㅇㅏㄹㅎ", "앓");
    H("ㄴㅓㄱㅅ", "넋");
    /* --- compound medials --- */
    H("ㄱㅗㅏ", "과");
    H("ㅇㅙ", "왜");
    H("ㄱㅗㅐ", "괘");
    H("ㅚ", "ㅚ");
    H("ㅇㅗㅣ", "외");
    H("ㅁㅜㅓ", "뭐");
    H("ㅁㅜㅔ", "뭬");
    H("ㄱㅜㅣ", "귀");
    H("ㅇㅡㅣ", "의");
    H("ㅗㅏ", "ㅘ");
    /* --- finals that cannot be finals (ㄸ ㅃ ㅉ) start a new syllable --- */
    H("ㄱㅏㄸㅏ", "가따");
    H("ㅇㅏㅃㅏ", "아빠");
    H("ㄱㅏㅉ", "가ㅉ");
    /* --- non-jamo keys finish the syllable --- */
    H("ㅎㅏㄴ ㄱㅡㄹ", "한 글");
    H("ㅋㅋㅋ!", "ㅋㅋㅋ!");
    H("ㄱㅏ1ㄴㅏ", "가1나");
    /* --- step-wise backspace --- */
    HP("ㄱㅗㅐㄴㅊㅏㄴㅎ", "괜찮");
    HP("ㄱㅗㅐㄴㅊㅏㄴㅎ\b", "괜찬");
    HP("ㄱㅗㅐㄴㅊㅏㄴㅎ\b\b", "괜차");
    HP("ㄱㅗㅐㄴㅊㅏㄴㅎ\b\b\b", "괜ㅊ");
    HP("ㄱㅗㅐㄴㅊㅏㄴㅎ\b\b\b\b", "괜");
    HP("ㄱㅗㅐㄴㅊㅏㄴㅎ\b\b\b\b\b", "");
    HP("ㅎㅏㄴㄱㅡ\b", "한ㄱ");
    HP("ㅎㅏㄴㄱㅡ\b\b", "한");
    HP("ㄱㅗㅏ\b", "고");
    HP("ㄷㅏㄹㄱ\b", "달");
    HP("ㄱ\bㄴㅏ", "나");

    /* --- romaji → hiragana --- */
    K("konnnichiha", "こんにちは");  /* "nn" commits ん immediately, so ん+に needs three n */
    K("arigatou", "ありがとう");
    K("nihongo", "にほんご");
    K("kanji", "かんじ");
    K("shinbun", "しんぶん");
    K("sinbun", "しんぶん");
    K("tokyo", "ときょ");
    K("toukyou", "とうきょう");
    K("kitte", "きって");
    K("zasshi", "ざっし");
    K("matcha", "まっちゃ");
    K("kan'i", "かんい");
    K("kani", "かに");
    K("tsukue", "つくえ");
    K("chotto", "ちょっと");
    K("fairu", "ふぁいる");
    K("ra-men", "らーめん");
    K("xtu", "っ");
    K("ltsu", "っ");
    K("wo", "を");
    K("n", "ん");
    K("xyz", "xyz");
    K("ka\b", "");
    K("kya\b", "き");   /* committed kana: the text field deletes one character */
    K("ky\ba", "か");   /* pending romaji: backspace removes one letter (ky → k) */
    K("shi.", "し。");
    K("kono,sono", "この、その");
    KK("ko-hi-", "コーヒー");
    KK("geemu", "ゲエム");
    KK("vaiorin", "ヴァイオリン");
    KK("nintendou", "ニンテンドウ");

    /* --- 천지인: 1ㅣ 2ㆍ 3ㅡ 4ㄱㅋㄲ 5ㄴㄹ 6ㄷㅌㄸ 7ㅂㅍㅃ 8ㅅㅎㅆ 9ㅈㅊㅉ 0ㅇㅁ, '>' = next --- */
    CJ("881254355", "한글");
    CJ("0125>52210", "안녕");
    CJ("012", "아");
    CJ("0221", "여");
    CJ("023", "오");
    CJ("0223", "요");
    CJ("032", "우");
    CJ("0322", "유");
    CJ("03", "으");
    CJ("01", "이");
    CJ("0121", "애");
    CJ("01221", "얘");
    CJ("0211", "에");
    CJ("02211", "예");
    CJ("02312", "와");
    CJ("023121", "왜");
    CJ("0231", "외");
    CJ("003221", "뭐");
    CJ("0032211", "뭬");
    CJ("4321", "귀");
    CJ("031", "의");
    CJ("41241", "가기");
    CJ("412412", "가가");
    CJ("02178612", "없다");
    CJ("612554", "닭");
    CJ("444124", "깍");
    CJ("41255", "갈");
    CJ("4125544", "갈ㅋ");
    CJ("41255444", "갈ㄲ");
    CJ("412554444", "갉");
    CJ("444<", "ㅋ");
    CJ("4124>4", "각ㄱ");
    CJ("41241>412", "가기가");
    CJ("24", "ㆍㄱ");
    CJP("42", "ㄱㆍ");
    CJP("422", "ㄱㆍㆍ");
    CJ("4222", "ㄱㆍ");
    CJ("4121 4", "개ㄱ");                      /* first space ends 개 only */
    CJ("6612", "타");
    CJ("66612", "따");
    CJ("7773", "쁘");
    CJ("999121", "째");
    CJ("12", "ㅏ");
    CJP("4125\b", "가");
    CJP("412\b", "ㄱ");
    CJP("41241\b", "각");
    CJP("4125\b\b\b", "");
    CJ("4125\b\b\b\b", "");
    CJ("41254\b", "간");
    CJ("881254355881254355", "한글한글");
    CJ("0125>5221>0", "안녕");
    CJ("4*", "ㄱ");                            /* unassigned keys are ignored */
    /* Samsung: while composing, the first space only ends the syllable; the next is a space */
    CJ("412 412", "가가");
    CJ("4 4", "ㄱㄱ");
    CJ("412  4", "가 ㄱ");
    CJ(" ", " ");
    CJ("001", "미");
    CJ("412001", "가미");
    CJ("0125> 4125", "안간");

    /* --- ケータイ toggle: 1あ 2か 3さ 4た 5な 6は 7ま 8や 9ら 0わ, * 小゛゜, # 、。 --- */
    JT("1", "あ");
    JT("11", "い");
    JT("111111", "ぁ");
    JT("1<", "ぉ");
    JT("11<", "あ");
    JT("222", "く");
    JT("2>2", "かか");
    JT("211", "かい");
    JT("5566666000", "にほん");
    JT("444", "つ");
    JT("444*", "っ");
    JT("444**", "づ");
    JT("444***", "つ");
    JT("6*", "ば");
    JT("6**", "ぱ");
    JT("2*", "が");
    JT("1*", "ぁ");
    JT("111*", "ぅ");
    JT("111**", "ゔ");
    JT("8888", "ゃ");
    JT("000", "ん");
    JT("0000", "ゎ");
    JT("00000", "ー");
    JT("##", "。");
    JT("2*2", "がか");
    JT("211\b", "か");
    JT("5*", "な");                            /* な has no variant */
    JT("*", "");
    JT("1 ", "あ ");

    /* --- 50音 / flick direct kana --- */
    JKD("にほん", "にほん");
    JKD("か゛", "が");
    JKD("は゜", "ぱ");
    JKD("は゛", "ば");
    JKD("つ@", "っ");
    JKD("つ@@", "づ");
    JKD("や@", "ゃ");
    JKD("カ゛", "ガ");
    JKD("ウ゛", "ヴ");
    JKD("か゜", "か");                          /* not applicable: ignored */
    JKD("ワ゛", "ヷ");                          /* katakana-only voiced ワヰヱヲ (U+30F7..30FA) */
    JKD("ヰ゛ヱ゛ヲ゛", "ヸヹヺ");
    JKD("ワ\xe3\x82\x99", "ヷ");                 /* combining ゛ U+3099 */
    JKD("ヷ゛", "ヷ");
    JKD("ワ゜", "ワ");
    JKD("わ゛", "わ");                          /* no precomposed hiragana form */
    JKD("゛", "");
    JKD("あい\b", "あ");
    JKD("ー、。", "ー、。");
    JKD("あ1", "あ1");

    /* --- romaji into a convertible reading --- */
    JR("nihongo", "にほんご");
    JRP("nihongo", "にほんご");
    JRP("kanj", "かんj");
    JRP("kanji", "かんじ");
    JR("ra-men", "らーめん");
    JR("kitte", "きって");
    JRP("ky\b", "k");
    JRP("ka\b", "");
    JR("nihon go", "にほん ご");                /* space ends the reading */
    JR("watashi,", "わたし、");

    /* --- pinyin / zhuyin / cangjie preedit --- */
    check(IME_ZH_PINYIN, "ni'hao", 0, "ni'hao");
    check(IME_ZH_PINYIN, "ni''hao", 0, "ni'hao");
    check(IME_ZH_PINYIN, "'ni", 0, "'ni");          /* leading ' is passed through */
    check(IME_ZH_PINYIN, "nihao", 1, "nihao");      /* flush commits the letters */
    check(IME_ZH_PINYIN, "ni\b", 0, "n");
    check(IME_ZH_PINYIN, "ni 1", 0, "ni 1");
    check(IME_ZH_ZHUYIN, "su3cl3", 0, "ㄋㄧˇㄏㄠˇ");
    check(IME_ZH_ZHUYIN, "ㄓㄨㄥ", 0, "ㄓㄨㄥ");
    check(IME_ZH_ZHUYIN, "su33", 0, "ㄋㄧˇ");        /* one tone per syllable */
    check(IME_ZH_ZHUYIN, "3", 0, "");
    check(IME_ZH_CANGJIE, "wirm", 0, "田戈口一");
    check(IME_ZH_CANGJIE, "abcdef", 0, "日月金木水");   /* max 5 codes */
    check(IME_ZH_CANGJIE, "日月", 0, "日月");
    check(IME_ZH_QUICK, "abc", 0, "日月");
    check(IME_ZH_CANGJIE, "ab\b", 0, "日");

    /* --- Russian ЙЦУКЕН on QWERTY positions --- */
    RU("ghbdtn", "привет");
    RU("Ghbdtn", "Привет");
    RU("vjcrdf", "москва");
    RU("`~", "ёЁ");
    RU("[]{}", "хъХЪ");
    RU(";':\"", "жэЖЭ");
    RU(",.<>", "бюБЮ");
    RU("/?", ".,");
    RU("1 #", "1 №");
    RU("ж", "ж");

    /* --- dead keys (US-International + spacing marks) --- */
    DK("'e", "é");
    DK("'E", "É");
    DK("`a", "à");
    DK("^o", "ô");
    DK("\"u", "ü");
    DK("~n", "ñ");
    DK("~a", "ã");
    DK("'c", "ç");
    DK("' ", "'");
    DK("''", "'");
    DK("'x", "'x");
    DK("'", "'");
    DKP("'", "'");
    DK("'^e", "'ê");
    DK("ˇc", "č");
    DK("ˇs", "š");
    DK("¸c", "ç");
    DK("˛a", "ą");
    DK("˝o", "ő");
    DK("˚a", "å");
    DK("¯a", "ā");
    DK("˘g", "ğ");
    DK("˙z", "ż");
    DK("´n", "ń");
    DK("´c", "ć");
    DK("¨y", "ÿ");
    DK("Cafe'", "Cafe'");
    DK("Caf'e", "Café");
    DK("'\b", "");
    DK("ab\b", "a");

    test_conversion();
    test_dict_api(argc > 1 ? argv[1] : "build");
    test_misc();
    test_reading_next_key();
    test_special_keys();
    test_cheonjiin_direct_compound();
    test_fuzz();
    test_commit_full();
    test_flush_full();
    test_candidates_full_reading();

    /* --- latin --- */
    check(IME_LATIN, "Abc 123", 1, "Abc 123");

    printf("%d/%d passed\n", total - failures, total);
    return failures ? 1 : 0;
}
