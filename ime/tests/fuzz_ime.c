/* Fuzz harness: one input = an optional dictionary image + a stream of operations.
 *
 *   byte 0      mode (mod IME_MODE_COUNT)
 *   byte 1..2   dictionary length L (little endian, 0 = none)
 *   L bytes     .imd image, opened with ime_dict_open_memory and attached to both slots
 *   rest        operations, two bytes each (see op())
 *
 * Checks, besides what ASan/UBSan find: the buffers stay within their limits,
 * ime_preedit fits IME_PREEDIT_MAX, ime_composing agrees with ime_preedit, and an
 * IME_FULL from ime_key / ime_cand_select with text already in the commit buffer
 * leaves the context exactly as it was (the "take and send again" contract).
 *
 * libFuzzer:  make fuzz          (clang -fsanitize=fuzzer,address,undefined -DIME_LIBFUZZER)
 * no libFuzzer: build/fuzz_ime [N | files...]  runs files, or N random inputs built
 *   from the fixture dictionaries in build/ with random damage (make test-fuzz).
 *   build/fuzz_ime seeds DIR  writes a start corpus (the fixtures + random operations).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ime.h"

static ime_dict dict;
static ime_cand_list cl;

#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "fuzz_ime: %s (line %d)\n", #cond, __LINE__); abort(); } } while (0)

static void invariants(const ime_ctx *c) {
    uint16_t t[IME_PREEDIT_MAX + 8];
    size_t n = ime_preedit(c, t, IME_PREEDIT_MAX);
    CHECK(n <= IME_PREEDIT_MAX);
    CHECK(c->commit_len <= IME_COMMIT_MAX);
    CHECK(c->reading_len <= IME_READING_MAX);
    CHECK(c->seq_len <= IME_SEQ_MAX);
    CHECK(c->romaji_len <= IME_ROMAJI_MAX);
    CHECK(c->history_len <= IME_HISTORY_MAX);
    CHECK((ime_composing(c) != 0) == (n > 0));
}

static uint32_t key_of(uint8_t a, uint8_t b) {
    switch (a % 12) {
    case 0: return IME_KEY_PAD(b % 12);
    case 1: return IME_KEY_NEXT + b % 3;            /* NEXT, TOGGLE_BACK, JA_MODIFY */
    case 2: return 'a' + b % 26;
    case 3: return 'A' + b % 26;
    case 4: return 0x3131u + b % 51;                /* compatibility jamo */
    case 5: return 0x3041u + b % 90;                /* hiragana .. ゚ */
    case 6: return 0x30A1u + b % 92;                /* katakana */
    case 7: return 0x3105u + b % 37;                /* bopomofo */
    case 8: return (uint32_t)" '`^\"~,.-[]!?;:/{}<>@#$&1234567890"[b % 35];
    case 9: { static const uint16_t m[] = {0x02C7, 0x02CA, 0x02CB, 0x02D9, 0x00B4, 0x00A8, 0x00B8, 0x02DB,
                                           0x02DD, 0x02DA, 0x00AF, 0x02D8, 0x309B, 0x309C, 0x3099, 0x318D};
              return m[b % 16]; }
    case 10: return (uint32_t)b << 8 | a;           /* anything in the BMP */
    default: return 0x110000u + b;                  /* unknown special keys */
    }
}

static void run(const uint8_t *data, size_t size) {
    ime_ctx c;
    if (size < 3) return;
    ime_init(&c, (ime_mode)(data[0] % IME_MODE_COUNT));
    size_t dl = (size_t)data[1] | (size_t)data[2] << 8;
    data += 3;
    size -= 3;
    if (dl > size) dl = size;
    if (dl && ime_dict_open_memory(&dict, data, dl) == 0) {
        ime_attach_dict(&c, 0, &dict);
        ime_attach_dict(&c, 1, &dict);
        /* direct lookups with keys made of the dictionary's own alphabet */
        for (size_t i = 0; i + 1 < size - dl && i < 64; i += 2) {
            uint16_t key[IME_DICT_KEY_MAX + 2];
            size_t kn = 1 + data[dl + i] % (IME_DICT_KEY_MAX + 2);
            for (size_t j = 0; j < kn; j++)
                key[j] = dict.alpha_n ? dict.alphabet[(data[dl + i + 1] + j * 7) % dict.alpha_n] : 0;
            cl.count = cl.text_len = 0;
            ime_dict_lookup(&dict, key, kn, (uint8_t)kn, &cl);
            CHECK(cl.count <= IME_CAND_MAX && cl.text_len <= IME_CAND_TEXT_MAX);
        }
    }
    data += dl;
    size -= dl;
    for (size_t i = 0; i + 1 < size; i += 2) {
        uint8_t a = data[i], b = data[i + 1];
        ime_ctx before = c;
        ime_result r = IME_OK;
        int guarded = c.commit_len > 0;
        switch (a >> 4) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
            r = ime_key(&c, key_of(a, b));
            break;
        case 9: case 10: ime_backspace(&c); break;
        case 11: {
            size_t n = ime_candidates(&c, &cl);
            CHECK(n == cl.count && n <= IME_CAND_MAX && cl.text_len <= IME_CAND_TEXT_MAX);
            for (size_t k = 0; k < n; k++) {
                CHECK(cl.len[k] >= 1 && cl.len[k] <= IME_COMMIT_MAX && cl.off[k] + cl.len[k] <= cl.text_len);
                CHECK(cl.consume[k] >= 1);
            }
            if (n) {
                guarded = c.commit_len > 0;
                before = c;
                r = ime_cand_select(&c, &cl, b % n);
            }
            break;
        }
        case 12: r = ime_flush(&c); if (r == IME_FULL && guarded) CHECK(memcmp(&before, &c, sizeof c) == 0); r = IME_OK; break;
        case 13: ime_set_mode(&c, (ime_mode)(b % IME_MODE_COUNT)); break;
        default: {                                     /* take some or all of the commit buffer */
            uint16_t t[IME_COMMIT_MAX];
            ime_take_commit(&c, t, (b & 1) ? IME_COMMIT_MAX : b % (IME_COMMIT_MAX + 1));
            break;
        }
        }
        if (r == IME_FULL && guarded) CHECK(memcmp(&before, &c, sizeof c) == 0);
        invariants(&c);
    }
    ime_flush(&c);
    invariants(&c);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    run(data, size);
    return 0;
}

#ifndef IME_LIBFUZZER
static uint32_t seed = 1u;
static uint32_t rnd(void) { seed = seed * 1103515245u + 12345u; return seed >> 8; }

int main(int argc, char **argv) {
    static uint8_t buf[1 << 16], dicts[4][4096];
    static size_t dn[4];
    static const char *names[4] = {"fixture_ja.imd", "fixture_zh.imd", "fixture_abbr.imd", "fixture_cj.imd"};
    long count = 200000;
    int seeds = argc > 2 && !strcmp(argv[1], "seeds");   /* fuzz_ime seeds DIR: libFuzzer start corpus */
    if (argc > 1 && argv[1][0] >= '0' && argv[1][0] <= '9') count = atol(argv[1]);
    else if (argc > 1 && !seeds) {                                /* replay files (crash reproducers) */
        for (int i = 1; i < argc; i++) {
            FILE *fp = fopen(argv[i], "rb");
            if (!fp) { perror(argv[i]); return 1; }
            size_t n = fread(buf, 1, sizeof buf, fp);
            fclose(fp);
            run(buf, n);
        }
        printf("fuzz_ime: %d file(s) ok\n", argc - 1);
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        char path[64];
        snprintf(path, sizeof path, "build/%s", names[i]);
        FILE *fp = fopen(path, "rb");
        if (fp) { dn[i] = fread(dicts[i], 1, sizeof dicts[i], fp); fclose(fp); }
    }
    if (seeds) count = 4 * IME_MODE_COUNT;
    for (long t = 0; t < count; t++) {
        size_t n = 3;
        int d = seeds ? (int)(t % 4) : (int)(rnd() % 5);
        buf[0] = seeds ? (uint8_t)(t / 4) : (uint8_t)rnd();
        size_t dl = d < 4 ? dn[d] : 0;
        memcpy(buf + 3, dicts[d < 4 ? d : 0], dl);
        if (dl && !seeds && rnd() % 4 == 0)                       /* damage the dictionary a little */
            for (int k = 1 + (int)(rnd() % 4); k > 0; k--) buf[3 + rnd() % dl] ^= (uint8_t)(1u << rnd() % 8);
        buf[1] = (uint8_t)dl;
        buf[2] = (uint8_t)(dl >> 8);
        n += dl;
        size_t ops = 2 * (1 + rnd() % 300);
        for (size_t k = 0; k < ops; k++) buf[n++] = (uint8_t)rnd();
        if (seeds) {
            char path[512];
            snprintf(path, sizeof path, "%s/seed%03ld", argv[2], t);
            FILE *fp = fopen(path, "wb");
            if (!fp) { perror(path); return 1; }
            fwrite(buf, 1, n, fp);
            fclose(fp);
        }
        run(buf, n);
    }
    printf("fuzz_ime: %ld %s ok\n", count, seeds ? "seed files written" : "random inputs");
    return 0;
}
#endif
