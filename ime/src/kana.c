/* Romaji → hiragana/katakana converter (Hepburn + Kunrei + common IME spellings).
 * Source file is UTF-8; kana are decoded to UTF-16 at commit time.
 */
#include <string.h>
#include "ime.h"
#include "ime_internal.h"

typedef struct { const char *r; const char *k; } rk_t;

static const rk_t TABLE[] = {
    {"a","あ"},{"i","い"},{"u","う"},{"e","え"},{"o","お"},
    {"ka","か"},{"ki","き"},{"ku","く"},{"ke","け"},{"ko","こ"},{"kya","きゃ"},{"kyu","きゅ"},{"kyo","きょ"},
    {"ca","か"},{"cu","く"},{"co","こ"},{"qa","くぁ"},{"qi","くぃ"},{"qe","くぇ"},{"qo","くぉ"},
    {"sa","さ"},{"si","し"},{"shi","し"},{"su","す"},{"se","せ"},{"so","そ"},
    {"sha","しゃ"},{"shu","しゅ"},{"she","しぇ"},{"sho","しょ"},{"sya","しゃ"},{"syu","しゅ"},{"sye","しぇ"},{"syo","しょ"},
    {"ta","た"},{"ti","ち"},{"chi","ち"},{"tu","つ"},{"tsu","つ"},{"te","て"},{"to","と"},
    {"cha","ちゃ"},{"chu","ちゅ"},{"che","ちぇ"},{"cho","ちょ"},{"tya","ちゃ"},{"tyu","ちゅ"},{"tye","ちぇ"},{"tyo","ちょ"},
    {"cya","ちゃ"},{"cyu","ちゅ"},{"cye","ちぇ"},{"cyo","ちょ"},
    {"tsa","つぁ"},{"tsi","つぃ"},{"tse","つぇ"},{"tso","つぉ"},{"thi","てぃ"},{"thu","てゅ"},{"twu","とぅ"},
    {"na","な"},{"ni","に"},{"nu","ぬ"},{"ne","ね"},{"no","の"},{"nya","にゃ"},{"nyu","にゅ"},{"nyo","にょ"},
    {"ha","は"},{"hi","ひ"},{"hu","ふ"},{"fu","ふ"},{"he","へ"},{"ho","ほ"},{"hya","ひゃ"},{"hyu","ひゅ"},{"hyo","ひょ"},
    {"fa","ふぁ"},{"fi","ふぃ"},{"fe","ふぇ"},{"fo","ふぉ"},{"fyu","ふゅ"},
    {"ma","ま"},{"mi","み"},{"mu","む"},{"me","め"},{"mo","も"},{"mya","みゃ"},{"myu","みゅ"},{"myo","みょ"},
    {"ya","や"},{"yu","ゆ"},{"ye","いぇ"},{"yo","よ"},
    {"ra","ら"},{"ri","り"},{"ru","る"},{"re","れ"},{"ro","ろ"},{"rya","りゃ"},{"ryu","りゅ"},{"ryo","りょ"},
    {"la","ぁ"},{"li","ぃ"},{"lu","ぅ"},{"le","ぇ"},{"lo","ぉ"},
    {"xa","ぁ"},{"xi","ぃ"},{"xu","ぅ"},{"xe","ぇ"},{"xo","ぉ"},
    {"lya","ゃ"},{"lyu","ゅ"},{"lyo","ょ"},{"xya","ゃ"},{"xyu","ゅ"},{"xyo","ょ"},
    {"ltu","っ"},{"xtu","っ"},{"ltsu","っ"},{"xtsu","っ"},{"lwa","ゎ"},{"xwa","ゎ"},{"lka","ゕ"},{"xka","ゕ"},{"lke","ゖ"},{"xke","ゖ"},
    {"wa","わ"},{"wi","うぃ"},{"we","うぇ"},{"wo","を"},{"wyi","ゐ"},{"wye","ゑ"},
    {"ga","が"},{"gi","ぎ"},{"gu","ぐ"},{"ge","げ"},{"go","ご"},{"gya","ぎゃ"},{"gyu","ぎゅ"},{"gyo","ぎょ"},
    {"za","ざ"},{"zi","じ"},{"ji","じ"},{"zu","ず"},{"ze","ぜ"},{"zo","ぞ"},
    {"ja","じゃ"},{"ju","じゅ"},{"je","じぇ"},{"jo","じょ"},{"jya","じゃ"},{"jyu","じゅ"},{"jye","じぇ"},{"jyo","じょ"},
    {"zya","じゃ"},{"zyu","じゅ"},{"zye","じぇ"},{"zyo","じょ"},
    {"da","だ"},{"di","ぢ"},{"du","づ"},{"de","で"},{"do","ど"},{"dya","ぢゃ"},{"dyu","ぢゅ"},{"dyo","ぢょ"},
    {"dhi","でぃ"},{"dhu","でゅ"},{"dwu","どぅ"},
    {"ba","ば"},{"bi","び"},{"bu","ぶ"},{"be","べ"},{"bo","ぼ"},{"bya","びゃ"},{"byu","びゅ"},{"byo","びょ"},
    {"pa","ぱ"},{"pi","ぴ"},{"pu","ぷ"},{"pe","ぺ"},{"po","ぽ"},{"pya","ぴゃ"},{"pyu","ぴゅ"},{"pyo","ぴょ"},
    {"va","ゔぁ"},{"vi","ゔぃ"},{"vu","ゔ"},{"ve","ゔぇ"},{"vo","ゔぉ"},
    {"nn","ん"},{"n'","ん"},{"xn","ん"},
};
#define TABLE_N (int)(sizeof(TABLE) / sizeof(TABLE[0]))

static int is_vowel(char ch) { return ch == 'a' || ch == 'i' || ch == 'u' || ch == 'e' || ch == 'o'; }

/* decode a UTF-8 BMP string and commit it (katakana mode shifts hiragana by +0x60) */
static ime_result commit_utf8(ime_ctx *c, const char *s) {
    ime_result r = IME_COMMITTED;
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        uint16_t ch;
        if (*p < 0x80) ch = *p++;
        else if ((*p & 0xE0) == 0xC0) { ch = (uint16_t)(((p[0] & 0x1F) << 6) | (p[1] & 0x3F)); p += 2; }
        else { ch = (uint16_t)(((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F)); p += 3; }
        if (c->mode == IME_ROMAJI_KATAKANA && ch >= 0x3041 && ch <= 0x3096) ch += 0x60;
        if (ime_internal_commit_char(c, ch) == IME_FULL) r = IME_FULL;
    }
    return r;
}

static void drop_front(ime_ctx *c, int n) {
    memmove(c->romaji, c->romaji + n, (size_t)(c->romaji_len - n + 1));
    c->romaji_len = (uint8_t)(c->romaji_len - n);
}

static int exact(const char *s, int n) {
    for (int i = 0; i < TABLE_N; i++)
        if ((int)strlen(TABLE[i].r) == n && memcmp(TABLE[i].r, s, (size_t)n) == 0) return i;
    return -1;
}
static int is_prefix(const char *s, int n) {
    for (int i = 0; i < TABLE_N; i++)
        if ((int)strlen(TABLE[i].r) > n && memcmp(TABLE[i].r, s, (size_t)n) == 0) return 1;
    return 0;
}

/* convert as much of the pending buffer as possible */
static ime_result convert(ime_ctx *c) {
    ime_result r = IME_OK;
    while (c->romaji_len > 0) {
        char *b = c->romaji;
        int n = c->romaji_len;
        /* sokuon: doubled consonant (except n) → っ + rest */
        if (n >= 2 && ((b[0] == b[1] && b[0] != 'n' && !is_vowel(b[0]) && b[0] >= 'a' && b[0] <= 'z')
                       || (b[0] == 't' && b[1] == 'c'))) {  /* "tch" (matcha) */
            r = commit_utf8(c, "っ");
            drop_front(c, 1);
            continue;
        }
        /* n before a consonant other than y/n → ん */
        if (n >= 2 && b[0] == 'n' && !is_vowel(b[1]) && b[1] != 'y' && b[1] != 'n' && b[1] != '\'') {
            r = commit_utf8(c, "ん");
            drop_front(c, 1);
            continue;
        }
        int i = exact(b, n);
        if (i >= 0 && !is_prefix(b, n)) {
            r = commit_utf8(c, TABLE[i].k);
            drop_front(c, n);
            continue;
        }
        if (i >= 0 || is_prefix(b, n)) break;     /* wait for more letters */
        /* no romaji starts like this: emit the first letter as-is */
        char one[2] = { b[0], 0 };
        r = commit_utf8(c, one);
        drop_front(c, 1);
    }
    return r;
}

void kana_flush(ime_ctx *c) {
    while (c->romaji_len > 0) {
        int i = exact(c->romaji, c->romaji_len);
        if (i >= 0) { commit_utf8(c, TABLE[i].k); c->romaji_len = 0; break; }
        if (c->romaji_len == 1 && c->romaji[0] == 'n') { commit_utf8(c, "ん"); c->romaji_len = 0; break; }
        char one[2] = { c->romaji[0], 0 };
        commit_utf8(c, one);
        drop_front(c, 1);
    }
    c->romaji[0] = 0;
}

ime_result kana_key(ime_ctx *c, uint32_t key) {
    if (key >= 'A' && key <= 'Z') key += 'a' - 'A';
    if ((key >= 'a' && key <= 'z') || (key == '\'' && c->romaji_len > 0)) {
        if (c->romaji_len >= IME_ROMAJI_MAX) convert(c);
        if (c->romaji_len >= IME_ROMAJI_MAX) {    /* still stuck: emit first letter */
            char one[2] = { c->romaji[0], 0 };
            commit_utf8(c, one);
            drop_front(c, 1);
        }
        c->romaji[c->romaji_len++] = (char)key;
        c->romaji[c->romaji_len] = 0;
        ime_result r = convert(c);
        return c->commit_len ? (r == IME_FULL ? IME_FULL : IME_COMMITTED) : IME_OK;
    }
    kana_flush(c);
    switch (key) {
    case '-': return commit_utf8(c, "ー");
    case ',': return commit_utf8(c, "、");
    case '.': return commit_utf8(c, "。");
    case '[': return commit_utf8(c, "「");
    case ']': return commit_utf8(c, "」");
    default:
        if (key > 0xFFFF) return c->commit_len ? IME_COMMITTED : IME_IGNORED;   /* romaji was flushed */
        return ime_internal_commit_char(c, (uint16_t)key);
    }
}

ime_result kana_backspace(ime_ctx *c) {
    if (c->romaji_len == 0) return IME_IGNORED;
    c->romaji[--c->romaji_len] = 0;
    return IME_OK;
}

size_t kana_preedit(const ime_ctx *c, uint16_t *out, size_t cap) {
    size_t n = 0;
    for (; n < c->romaji_len && n < cap; n++) out[n] = (uint16_t)(unsigned char)c->romaji[n];
    return n;
}
