/* The candidate preview of applet/source/main.c refresh_cands(): while a ケータイ multi-tap is pending, the applet
 * calls ime_candidates() on a copy of the engine.  Check against the engine (ime/) (no dictionary: kana candidates)
 * that the preview leaves the engine alone, lists what the engine lists once the tap ends, and that selecting from
 * the preview list on the engine itself gives the right text. */
#include <stdio.h>
#include <string.h>
#include "ime.h"
#include "uilogic.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static ime_cand_list a, b;

static int same_list(const ime_cand_list *x, const ime_cand_list *y) {
    if (x->count != y->count) return 0;
    for (size_t i = 0; i < x->count; i++) {
        uint16_t s[64], t[64];
        size_t n = ime_cand_get(x, i, s, 64), m = ime_cand_get(y, i, t, 64);
        if (n != m || memcmp(s, t, n * 2) || x->consume[i] != y->consume[i]) return 0;
    }
    return 1;
}
/* the applet's refresh_cands() decision, on the given engine */
static size_t preview(const ime_ctx *e, int pred_on, ime_cand_list *out) {
    static ime_ctx scratch;
    switch (ui_cands_source(pred_on, e->reading_len, e->romaji_len, e->tap_key)) {
    case UI_CANDS_LIVE: scratch = *e; return ime_candidates(&scratch, out);   /* LIVE changes nothing: same result */
    case UI_CANDS_PREVIEW: scratch = *e; return ime_candidates(&scratch, out);
    default: return 0;
    }
}

int main(void) {
    static const uint16_t KI[] = {0x304D}, KI_KATA[] = {0x30AD}, KAKI[] = {0x304B, 0x304D};
    ime_ctx e, before;
    uint16_t out[64];

    /* か (key 2) then き (key 2 again): tap still pending */
    ime_init(&e, IME_JA_TOGGLE);
    ime_key(&e, IME_KEY_PAD(2));
    ime_key(&e, IME_KEY_PAD(2));
    CHECK(e.tap_key != 0 && e.reading_len == 1);
    CHECK(ui_cands_source(1, e.reading_len, e.romaji_len, e.tap_key) == UI_CANDS_PREVIEW);
    before = e;
    size_t n = preview(&e, 1, &a);
    CHECK(memcmp(&before, &e, sizeof e) == 0);        /* engine untouched: the tap still cycles */
    CHECK(n == 2);
    CHECK(ime_cand_get(&a, 0, out, 64) == 1 && out[0] == KI[0]);
    CHECK(ime_cand_get(&a, 1, out, 64) == 1 && out[0] == KI_KATA[0]);
    CHECK(preview(&e, 0, &a) == 0);                    /* dictionary tab off: nothing */
    preview(&e, 1, &a);

    /* same list as the engine gives after the tap ends (⇨) */
    ime_ctx ended = e;
    ime_key(&ended, IME_KEY_NEXT);
    CHECK(ended.tap_key == 0);
    CHECK(ime_candidates(&ended, &b) == 2 && same_list(&a, &b));

    /* tapping on still cycles: き → く */
    ime_key(&e, IME_KEY_PAD(2));
    CHECK(ime_preedit(&e, out, 64) == 1 && out[0] == 0x304F);
    preview(&e, 1, &a);
    CHECK(a.count == 2 && ime_cand_get(&a, 0, out, 64) == 1 && out[0] == 0x304F);

    /* selecting the preview's katakana on the engine itself (tap pending) */
    ime_cand_select(&e, &a, 1);
    CHECK(ime_take_commit(&e, out, 64) == 1 && out[0] == 0x30AF);   /* ク */
    CHECK(e.reading_len == 0 && e.tap_key == 0 && !ime_composing(&e));

    /* two kana, second pending: か ⇨ き → candidates for the whole reading */
    ime_init(&e, IME_JA_TOGGLE);
    ime_key(&e, IME_KEY_PAD(2));
    ime_key(&e, IME_KEY_NEXT);
    ime_key(&e, IME_KEY_PAD(2));
    ime_key(&e, IME_KEY_PAD(2));
    CHECK(e.tap_key != 0 && e.reading_len == 2);
    CHECK(preview(&e, 1, &a) == 2);
    CHECK(ime_cand_get(&a, 0, out, 64) == 2 && !memcmp(out, KAKI, 4));
    ime_cand_select(&e, &a, 0);
    CHECK(ime_take_commit(&e, out, 64) == 2 && !memcmp(out, KAKI, 4));

    /* romaji with a pending consonant: no list (unchanged behaviour); complete syllable: live list */
    ime_init(&e, IME_JA_ROMAJI);
    ime_key(&e, 'k'); ime_key(&e, 'a'); ime_key(&e, 'k');
    CHECK(e.romaji_len == 1 && preview(&e, 1, &a) == 0);
    ime_key(&e, 'i');
    CHECK(e.romaji_len == 0 && e.tap_key == 0);
    CHECK(ui_cands_source(1, e.reading_len, e.romaji_len, e.tap_key) == UI_CANDS_LIVE);
    CHECK(preview(&e, 1, &a) == 2);

    printf("cand_preview: %d/%d ok\n", total - fails, total);
    return fails != 0;
}
