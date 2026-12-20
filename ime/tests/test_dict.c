/* Conversion tests against the real generated dictionaries:
 *     make dicts && make test-dict
 * Each dictionary is read from its file through a counting stdio reader, the
 * way the 3DS/Wii U keyboards read it from the SD card.
 */
#include <stdio.h>
#include <string.h>
#include "ime.h"

static int failures, total;

typedef struct { FILE *fp; unsigned long calls, bytes; } counted;
static size_t counted_read(void *user, uint32_t off, void *buf, size_t len) {
    counted *c = (counted *)user;
    c->calls++;
    c->bytes += len;
    if (fseek(c->fp, (long)off, SEEK_SET) != 0) return 0;
    return fread(buf, 1, len, c->fp);
}

static void utf16_to_utf8(const uint16_t *s, size_t n, char *out) {
    for (size_t i = 0; i < n; i++) {
        uint32_t c = s[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n) { c = 0x10000 + ((c - 0xD800) << 10) + (s[++i] - 0xDC00); }
        if (c < 0x80) *out++ = (char)c;
        else if (c < 0x800) { *out++ = (char)(0xC0 | (c >> 6)); *out++ = (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { *out++ = (char)(0xE0 | (c >> 12)); *out++ = (char)(0x80 | ((c >> 6) & 0x3F)); *out++ = (char)(0x80 | (c & 0x3F)); }
        else { *out++ = (char)(0xF0 | (c >> 18)); *out++ = (char)(0x80 | ((c >> 12) & 0x3F)); *out++ = (char)(0x80 | ((c >> 6) & 0x3F)); *out++ = (char)(0x80 | (c & 0x3F)); }
    }
    *out = 0;
}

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

enum { JA, PS, PT, AS, AT, ZT, CJ, QK, ND };
static const char *NAMES[ND] = {"ja_kanji", "zh_pinyin_s", "zh_pinyin_t", "zh_pinyin_abbr_s", "zh_pinyin_abbr_t",
                                "zh_zhuyin_t", "zh_cangjie", "zh_quick"};
static ime_dict dicts[ND];
static counted io[ND];
static int have[ND];
static ime_cand_list cl;

/* want must appear among the first `within` candidates */
static void conv(ime_mode mode, int d0, int d1, const char *keys, const char *want, size_t within) {
    if (!have[d0] || (d1 >= 0 && !have[d1])) return;
    ime_ctx c;
    ime_init(&c, mode);
    ime_attach_dict(&c, 0, &dicts[d0]);
    if (d1 >= 0) ime_attach_dict(&c, 1, &dicts[d1]);
    uint32_t k[64];
    size_t n = utf8_decode(keys, k, 64);
    for (size_t i = 0; i < n; i++) ime_key(&c, k[i]);
    unsigned long b0 = io[d0].bytes, r0 = io[d0].calls;
    size_t cn = ime_candidates(&c, &cl);
    char got[4096] = "", one[256];
    int pos = -1;
    for (size_t i = 0; i < cn; i++) {
        uint16_t t[64];
        utf16_to_utf8(t, ime_cand_get(&cl, i, t, 64), one);
        if (i < 8) { if (i) strcat(got, " "); strcat(got, one); }
        if (pos < 0 && strcmp(one, want) == 0) pos = (int)i;
    }
    total++;
    int ok = pos >= 0 && (size_t)pos < within;
    if (!ok) failures++;
    printf("%s %-14s %-12s -> #%d of %u  [%s]  (%lu reads, %lu bytes)\n", ok ? "ok  " : "FAIL", NAMES[d0], keys, pos,
           (unsigned)cn, got, io[d0].calls - r0, io[d0].bytes - b0);
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "dict/out";
    printf("sizeof(ime_ctx)=%u sizeof(ime_dict)=%u sizeof(ime_cand_list)=%u\n", (unsigned)sizeof(ime_ctx),
           (unsigned)sizeof(ime_dict), (unsigned)sizeof(ime_cand_list));
    for (int i = 0; i < ND; i++) {
        char path[512];
        snprintf(path, sizeof(path), "%s/%s.imd", dir, NAMES[i]);
        io[i].fp = fopen(path, "rb");
        have[i] = io[i].fp && ime_dict_open(&dicts[i], counted_read, &io[i]) == 0;
        printf("%-18s %s (%u keys, %u blocks)\n", NAMES[i], have[i] ? "loaded" : "MISSING",
               have[i] ? (unsigned)dicts[i].nentries : 0, have[i] ? (unsigned)dicts[i].nblocks : 0);
        if (!have[i]) { total++; failures++; }
    }
    /* Japanese (romaji and kana input share the reading) */
    conv(IME_JA_ROMAJI, JA, -1, "kanji", "漢字", 5);      /* Mozc unigram cost ranks 感じ first */
    conv(IME_JA_ROMAJI, JA, -1, "nihon", "日本", 3);
    conv(IME_JA_ROMAJI, JA, -1, "toukyou", "東京", 2);
    conv(IME_JA_ROMAJI, JA, -1, "watashi", "私", 3);
    conv(IME_JA_ROMAJI, JA, -1, "gakkou", "学校", 2);
    conv(IME_JA_ROMAJI, JA, -1, "denwa", "電話", 2);
    conv(IME_JA_ROMAJI, JA, -1, "nintendou", "任天堂", 3);
    conv(IME_JA_ROMAJI, JA, -1, "kankokugo", "韓国語", 3);
    conv(IME_JA_KANA, JA, -1, "やま", "山", 3);
    /* pinyin simplified / traditional, abbreviations */
    conv(IME_ZH_PINYIN, PS, AS, "nihao", "你好", 1);
    conv(IME_ZH_PINYIN, PS, AS, "zhongguo", "中国", 1);
    conv(IME_ZH_PINYIN, PS, AS, "beijing", "北京", 1);
    conv(IME_ZH_PINYIN, PS, AS, "shi", "是", 3);
    conv(IME_ZH_PINYIN, PS, AS, "wo", "我", 2);
    conv(IME_ZH_PINYIN, PS, AS, "xi'an", "西安", 12);    /* the separator does not re-rank yet */
    conv(IME_ZH_PINYIN, PS, AS, "nh", "你好", 10);
    conv(IME_ZH_PINYIN, PS, AS, "zg", "中国", 3);
    conv(IME_ZH_PINYIN, PS, AS, "lv", "绿", 3);
    conv(IME_ZH_PINYIN, PT, AT, "zhongguo", "中國", 1);
    conv(IME_ZH_PINYIN, PT, AT, "taiwan", "台灣", 2);
    /* zhuyin (bopomofo keys and Daqian ASCII keys) */
    conv(IME_ZH_ZHUYIN, ZT, -1, "ㄓㄨㄥㄍㄨㄛˊ", "中國", 1);
    conv(IME_ZH_ZHUYIN, ZT, -1, "su3cl3", "你好", 1);
    conv(IME_ZH_ZHUYIN, ZT, -1, "ㄊㄞˊㄨㄢ", "台灣", 2);
    /* Cangjie / Quick */
    conv(IME_ZH_CANGJIE, CJ, -1, "a", "日", 1);
    conv(IME_ZH_CANGJIE, CJ, -1, "wirm", "國", 1);
    conv(IME_ZH_CANGJIE, CJ, -1, "onf", "你", 1);
    conv(IME_ZH_CANGJIE, CJ, -1, "hqi", "我", 1);
    conv(IME_ZH_QUICK, QK, -1, "ab", "明", 5);
    conv(IME_ZH_QUICK, QK, -1, "hi", "我", 5);
    for (int i = 0; i < ND; i++)
        if (io[i].fp) fclose(io[i].fp);
    printf("%d/%d passed\n", total - failures, total);
    return failures ? 1 : 0;
}
