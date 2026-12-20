/* Host test: the keyboard follows the engine's IME_FULL contract.
 * Builds against the engine in ime/ (as the applet does). */
#include <stdio.h>
#include <string.h>
#include "imefull.h"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static ime_ctx ime;
static uint16_t text[4096];
static size_t tl;
static void take(void) {   /* same as main.c take_commit */
    uint16_t t[IME_COMMIT_MAX];
    size_t n = ime_take_commit(&ime, t, IME_COMMIT_MAX);
    memcpy(text + tl, t, n * sizeof t[0]);
    tl += n;
}
static size_t preedit_len(void) {
    uint16_t pe[IME_PREEDIT_MAX];
    return ime_preedit(&ime, pe, IME_PREEDIT_MAX);
}
/* what main.c type_code does, before (fixed = 0) and after (fixed = 1) */
static void type(uint32_t k, int fixed) {
    if (fixed) imefull_key(&ime, k, take); else ime_key(&ime, k);
    take();
}
static void flush_take(int fixed) {
    if (fixed) imefull_flush(&ime, take); else ime_flush(&ime);
    take();
}
static void fill_reading(ime_mode m, const char *unit, int reps, int fixed) {
    ime_init(&ime, m);
    tl = 0;
    for (int i = 0; i < reps; i++)
        for (const char *p = unit; *p; p++) type((unsigned char)*p, fixed);
}

/* a key after a full 32-unit reading must be committed after the reading */
static void key_after_full_reading(ime_mode m, const char *unit, uint32_t key) {
    fill_reading(m, unit, IME_READING_MAX, 0);
    CHECK(ime.reading_len == IME_READING_MAX);
    CHECK(ime_key(&ime, key) == IME_FULL);           /* the case being fixed exists */

    fill_reading(m, unit, IME_READING_MAX, 1);
    type(key, 1);
    CHECK(tl == IME_READING_MAX + 1);
    CHECK(tl && text[tl - 1] != 0);
    CHECK(preedit_len() == 0);
    /* the old code dropped it */
    fill_reading(m, unit, IME_READING_MAX, 0);
    type(key, 0);
    CHECK(tl == IME_READING_MAX);                    /* documents the old loss */
}

int main(void) {
    static const uint32_t ja_keys[] = {'!', ' ', '1', 0x3001};
    for (size_t i = 0; i < sizeof ja_keys / sizeof ja_keys[0]; i++)
        key_after_full_reading(IME_JA_ROMAJI, "ka", ja_keys[i]);
    key_after_full_reading(IME_ZH_PINYIN, "a", ' ');
    key_after_full_reading(IME_ZH_PINYIN, "a", '!');

    /* the committed text keeps its order: reading first, then the key */
    fill_reading(IME_JA_ROMAJI, "ka", IME_READING_MAX, 1);
    type('!', 1);
    CHECK(tl == 33 && text[0] == 0x304B && text[31] == 0x304B && text[32] == '!');

    /* full reading + pending romaji: one flush (Enter, D-pad, buttons) must
     * commit everything, not leave the tail in the preedit at the old cursor */
    fill_reading(IME_JA_ROMAJI, "ka", IME_READING_MAX, 1);
    type('k', 1);
    CHECK(ime.reading_len == IME_READING_MAX && preedit_len() == IME_READING_MAX + 1);
    flush_take(1);
    CHECK(tl == IME_READING_MAX + 1 && preedit_len() == 0);
    CHECK(text[32] == 'k');
    fill_reading(IME_JA_ROMAJI, "ka", IME_READING_MAX, 0);
    type('k', 0);
    flush_take(0);
    CHECK(preedit_len() != 0);                       /* documents the old leftover */

    /* language switch with a full reading + romaji: the mode must change */
    fill_reading(IME_JA_ROMAJI, "ka", IME_READING_MAX, 1);
    type('k', 1);
    flush_take(1);
    CHECK(imefull_set_mode(&ime, IME_HANGUL_2BEOL, take) != IME_FULL);
    CHECK(ime.mode == IME_HANGUL_2BEOL);
    take();
    CHECK(tl == IME_READING_MAX + 1);

    /* set_mode straight away (without the flush first) also ends up switched */
    fill_reading(IME_JA_ROMAJI, "ka", IME_READING_MAX, 1);
    type('k', 1);
    CHECK(imefull_set_mode(&ime, IME_HANGUL_2BEOL, take) != IME_FULL);
    CHECK(ime.mode == IME_HANGUL_2BEOL);
    take();
    CHECK(tl == IME_READING_MAX + 1 && preedit_len() == 0);

    /* rollback case: the buffer already holds text when the key comes */
    ime_init(&ime, IME_JA_ROMAJI);
    tl = 0;
    for (int i = 0; i < IME_READING_MAX; i++) { ime_key(&ime, 'k'); ime_key(&ime, 'a'); }
    ime_key(&ime, ' ');      /* no take: 32 units sit in the commit buffer */
    for (int i = 0; i < 3; i++) { ime_key(&ime, 'k'); ime_key(&ime, 'a'); }
    CHECK(imefull_key(&ime, '!', take) != IME_FULL);
    take();
    CHECK(preedit_len() == 0);

    /* nothing changes for ordinary input */
    for (int m = 0; m < IME_MODE_COUNT; m++) {
        ime_init(&ime, (ime_mode)m);
        tl = 0;
        const char *s = "hanguel ka abc!";
        for (const char *p = s; *p; p++) type((unsigned char)*p, 1);
        flush_take(1);
        CHECK(preedit_len() == 0);
        CHECK(tl > 0 && tl < 64);
    }

    if (fails) { printf("test_imefull: %d of %d checks failed\n", fails, checks); return 1; }
    printf("test_imefull ok (%d checks)\n", checks);
    return 0;
}
