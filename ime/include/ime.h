/* ime — platform independent IME engine (C99, no allocation)
 *
 * Everything below the "extension" markers was added after the first release.
 * The original API (ime_init/ime_set_mode/ime_key/ime_backspace/ime_flush/
 * ime_preedit/ime_take_commit and the first four modes) behaves exactly as
 * before; new modes, keys and functions are additions only.
 * Usage of every mode: docs/API.md
 */
#ifndef HANGUL_IME_CORE_IME_H
#define HANGUL_IME_CORE_IME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    IME_LATIN = 0,          /* keys are committed as-is */
    IME_HANGUL_2BEOL,       /* keys = compatibility jamo U+3131..U+3163 */
    IME_ROMAJI_HIRAGANA,    /* keys = ASCII letters, '-' (長音) */
    IME_ROMAJI_KATAKANA,
    /* ---- extension modes ---- */
    IME_HANGUL_CHEONJIIN,   /* 12-key 천지인 (the only 12-key hangul): keys = IME_KEY_PAD(n), see docs/API.md */
    IME_JA_KANA,            /* 50音表 / flick: keys = kana code points, ゛ ゜ IME_KEY_JA_MODIFY; reading → conversion */
    IME_JA_TOGGLE,          /* ケータイ 12-key toggle input: IME_KEY_PAD(n); reading → conversion */
    IME_JA_ROMAJI,          /* romaji → hiragana reading → kana-kanji conversion */
    IME_ZH_PINYIN,          /* ASCII letters (v = ü, ' = syllable separator) → reading → hanzi */
    IME_ZH_ZHUYIN,          /* bopomofo U+3105..U+3129 (+ tone marks) or Daqian ASCII keys → hanzi */
    IME_ZH_CANGJIE,         /* 倉頡: a..y (or the radical characters 日月金…) up to 5 codes */
    IME_ZH_QUICK,           /* 速成 (simplified Cangjie): up to 2 codes */
    IME_CYRILLIC_RU,        /* ASCII on QWERTY positions → ЙЦУКЕН; Cyrillic keys pass through */
    IME_LATIN_DEADKEY,      /* US-International style dead keys ' ` ^ " ~ and spacing marks ´ ¨ ˇ … */
    IME_MODE_COUNT
} ime_mode;

typedef enum {
    IME_OK = 0,      /* preedit changed, nothing committed */
    IME_COMMITTED,   /* text was committed → call ime_take_commit */
    IME_IGNORED,     /* nothing to do (e.g. backspace with empty preedit: delete committed text) */
    IME_FULL,        /* commit buffer full — take it and retry */
} ime_result;

#define IME_COMMIT_MAX  32
#define IME_HISTORY_MAX 8
#define IME_ROMAJI_MAX  4

/* ---- extension limits ---- */
#define IME_READING_MAX 32      /* JA/ZH composition (UTF-16 units) */
#define IME_SEQ_MAX     16      /* keypad hangul: pending jamo elements */
#define IME_PREEDIT_MAX 48      /* enough for ime_preedit() in every mode */

/* ---- extension: special keys (values above U+10FFFF never collide with text) ---- */
#define IME_KEY_BASE        0x110000u
#define IME_KEY_PAD(n)      (IME_KEY_BASE + (uint32_t)(n))  /* 12-key pad digit 0..9 */
#define IME_KEY_PAD_STAR    (IME_KEY_BASE + 10u)
#define IME_KEY_PAD_HASH    (IME_KEY_BASE + 11u)
#define IME_KEY_NEXT        (IME_KEY_BASE + 0x20u) /* end the current multi-tap (timeout / → key) */
#define IME_KEY_TOGGLE_BACK (IME_KEY_BASE + 0x21u) /* step the last multi-tap backwards (逆トグル) */
#define IME_KEY_JA_MODIFY   (IME_KEY_BASE + 0x22u) /* 小゛゜: cycle small/dakuten/handakuten of last kana */

struct ime_dict;

typedef struct {
    ime_mode mode;
    /* hangul: choseong / jungseong index (-1 = empty), jongseong index (0 = none) */
    int8_t cho, jung, jong;
    int8_t history[IME_HISTORY_MAX][3]; /* snapshots for step-wise backspace */
    uint8_t history_len;
    /* romaji: pending ASCII letters not yet converted */
    char romaji[IME_ROMAJI_MAX + 1];
    uint8_t romaji_len;
    /* committed UTF-16 text waiting to be taken by the caller */
    uint16_t commit[IME_COMMIT_MAX];
    uint8_t commit_len;

    /* ---- extension state (zeroed by ime_init; treat as private) ---- */
    uint16_t reading[IME_READING_MAX];  /* JA/ZH text waiting for conversion */
    uint8_t reading_len;
    uint8_t sink_reading;               /* internal: route commits into reading */
    uint8_t tap_key;                    /* last multi-tap key + 1 (0 = none) */
    uint8_t tap_index;                  /* position in that key's cycle */
    uint16_t seq[IME_SEQ_MAX];          /* keypad hangul jamo elements */
    uint8_t seq_len;
    uint8_t tap_prev_len;               /* seq_len / reading_len before the last tap */
    uint16_t tap_prev;                  /* element / kana replaced by the last tap */
    uint16_t dead;                      /* pending dead key (0 = none) */
    struct ime_dict *dict[2];           /* attached dictionaries (kept by ime_set_mode) */
    uint8_t commit_lost;                /* internal: a commit hit the full buffer */
} ime_ctx;

void       ime_init(ime_ctx *ctx, ime_mode mode);
ime_result ime_set_mode(ime_ctx *ctx, ime_mode mode); /* flushes the current preedit; IME_FULL = mode unchanged */
ime_result ime_key(ime_ctx *ctx, uint32_t key);
ime_result ime_backspace(ime_ctx *ctx);
ime_result ime_flush(ime_ctx *ctx);                   /* commit whatever is being composed (IME_FULL: take, call again) */
size_t     ime_preedit(const ime_ctx *ctx, uint16_t *out, size_t cap);
size_t     ime_take_commit(ime_ctx *ctx, uint16_t *out, size_t cap);

/* =====================================================================
 * Extension API
 * ===================================================================== */

/* True while something is being composed (preedit not empty). */
int ime_composing(const ime_ctx *ctx);

/* ---- 12-key hangul (천지인) ------------------------------------------ */
/* Multi-tap jamo cycle of pad key k (0..11, 10 = *, 11 = #), 0-terminated, e.g.
 * key 4 = ㄱ ㅋ ㄲ.  NULL outside 천지인 mode; empty for the unassigned * and #. */
const uint16_t *ime_keypad_key_jamo(const ime_ctx *ctx, int k);
/* Key-cap label of pad key k as printed on Samsung 천지인: at most two jamo and
 * no double consonants (ㄱㅋ ㄴㄹ ㄷㅌ ㅂㅍ ㅅㅎ ㅈㅊ ㅇㅁ, ㅣ ㆍ ㅡ), 0-terminated. */
const uint16_t *ime_keypad_key_label(const ime_ctx *ctx, int k);

/* ---- Japanese ------------------------------------------------------- */
/* Labels for drawing the ケータイ pad: kana cycle of key k (0..11), 0-terminated. */
const uint16_t *ime_ja_toggle_key_kana(int k);

/* ---- dictionaries (kana→kanji, pinyin/zhuyin/cangjie→hanzi) ---------- */
/* Read len bytes at offset into buf; return the number of bytes read. */
typedef size_t (*ime_dict_read_fn)(void *user, uint32_t offset, void *buf, size_t len);

#define IME_DICT_BLOCK_MAX 4096
#define IME_DICT_KEY_MAX   24

typedef struct ime_dict {
    ime_dict_read_fn read;
    void *user;
    uint32_t nblocks, index_off, nentries;
    uint16_t flags;
    uint8_t  alpha_n;
    uint16_t alphabet[255];             /* symbol i+1 = alphabet[i] (sorted) */
    int32_t  cached;                    /* block in buf (-1 = none) */
    uint16_t cached_len;
    uint8_t  buf[IME_DICT_BLOCK_MAX];
    const uint8_t *mem;                 /* ime_dict_open_memory */
    size_t   mem_size;
} ime_dict;

/* 0 = ok, <0 = bad file.  The dictionary keeps reading through `read`, so the
 * file (e.g. an SD card FILE*) must stay open.  Memory use: sizeof(ime_dict). */
int  ime_dict_open(ime_dict *d, ime_dict_read_fn read, void *user);
int  ime_dict_open_memory(ime_dict *d, const void *data, size_t size);
/* stdio helper (src/dict_stdio.c): `fp` is a FILE* opened "rb". */
int  ime_dict_open_stdio(ime_dict *d, void *fp);

/* slot 0 = main dictionary, slot 1 = secondary (pinyin abbreviations). NULL detaches. */
void ime_attach_dict(ime_ctx *ctx, int slot, ime_dict *d);

#define IME_CAND_MAX      128
#define IME_CAND_TEXT_MAX 2048

typedef struct {
    uint16_t count;
    uint16_t text_len;
    uint16_t off[IME_CAND_MAX];         /* start of candidate i in text */
    uint8_t  len[IME_CAND_MAX];         /* length of candidate i (UTF-16 units) */
    uint8_t  consume[IME_CAND_MAX];     /* reading units replaced by candidate i */
    uint16_t text[IME_CAND_TEXT_MAX];
} ime_cand_list;

/* Look up candidates for the current reading (JA/ZH modes).  Order: whole
 * reading first, then shorter leading segments; JA always ends with the plain
 * hiragana and katakana readings.  Returns the count (0 = nothing to convert).
 * Candidates longer than IME_COMMIT_MAX are left out.  JA romaji: a pending
 * romaji tail that no longer fits a full reading stays pending. */
size_t ime_candidates(ime_ctx *ctx, ime_cand_list *out);
/* Copy candidate i; returns its length. */
size_t ime_cand_get(const ime_cand_list *list, size_t i, uint16_t *out, size_t cap);
/* Commit candidate i and remove the reading part it replaces; the rest of the
 * reading stays in the preedit (call ime_candidates again to go on). */
ime_result ime_cand_select(ime_ctx *ctx, const ime_cand_list *list, size_t i);
/* Exact lookup in one dictionary, appended to out (consume = value stored). */
size_t ime_dict_lookup(ime_dict *d, const uint16_t *key, size_t keylen, uint8_t consume, ime_cand_list *out);

/* ---- European accents ----------------------------------------------- */
/* Long-press popup: accented variants of `base` (e.g. 'e' → è é ê ë ē ė ę ě …). */
size_t ime_accent_variants(uint32_t base, uint16_t *out, size_t cap);
/* Dead-key composition: spacing mark or ASCII dead key + base → composed char (0 = none). */
uint16_t ime_dead_compose(uint32_t dead, uint32_t base);

#ifdef __cplusplus
}
#endif
#endif
