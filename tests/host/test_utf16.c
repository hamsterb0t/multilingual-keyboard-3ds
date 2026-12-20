/* utf16.h: round trips, invalid / truncated UTF-8, surrogate pairs, buffer limits. */
#include "utf16.h"
#include "check.h"
#include <string.h>

int main(void) {
    uint16_t u[16];
    char o[32];
    /* ASCII, 2-byte, 3-byte (한), 4-byte (U+1F600 -> surrogate pair) */
    size_t n = u8_to_u16("A\xC3\xA9\xED\x95\x9C\xF0\x9F\x98\x80", u, 16);
    CHECK(n == 5 && u[0] == 'A' && u[1] == 0xE9 && u[2] == 0xD55C && u[3] == 0xD83D && u[4] == 0xDE00);
    CHECK(u16_to_u8(u, n, o, sizeof o) == 10 && !strcmp(o, "A\xC3\xA9\xED\x95\x9C\xF0\x9F\x98\x80"));
    /* truncated sequence at the end: no read past the NUL, one U+FFFD per bad lead byte */
    char t1[] = {'x', (char)0xE1, (char)0x84, 0, 'Z', 0};   /* bytes after the NUL must not be read */
    n = u8_to_u16(t1, u, 16);
    CHECK(n == 3 && u[0] == 'x' && u[1] == 0xFFFD && u[2] == 0xFFFD);
    char t2[] = {(char)0xC3, 0, 'Z', 0};
    n = u8_to_u16(t2, u, 16);
    CHECK(n == 1 && u[0] == 0xFFFD);
    /* lone continuation byte, overlong, encoded surrogate, > U+10FFFF */
    CHECK(u8_to_u16("\x80", u, 16) == 1 && u[0] == 0xFFFD);
    CHECK(u8_to_u16("\xC0\xAF", u, 16) == 1 && u[0] == 0xFFFD);
    CHECK(u8_to_u16("\xED\xA0\x80", u, 16) == 1 && u[0] == 0xFFFD);
    CHECK(u8_to_u16("\xF4\x90\x80\x80", u, 16) == 1 && u[0] == 0xFFFD);
    /* capacity: stops before a pair that does not fit, never writes past cap */
    uint16_t small[2] = {0, 0x7777};
    CHECK(u8_to_u16("a\xF0\x9F\x98\x80", small, 1) == 1 && small[1] == 0x7777);
    CHECK(u8_to_u16("abc", u, 0) == 0);
    /* lone surrogates -> U+FFFD */
    uint16_t ls[] = {0xD800, 'a', 0xDC00};
    CHECK(u16_to_u8(ls, 3, o, sizeof o) == 7 && !memcmp(o, "\xEF\xBF\xBD" "a" "\xEF\xBF\xBD", 8));
    /* output buffer: always NUL-terminated, never splits a character */
    uint16_t han[] = {0xD55C, 0xD55C, 0xD55C};
    char sm[8];
    memset(sm, 'Q', sizeof sm);
    CHECK(u16_to_u8(han, 3, sm, 7) == 6 && sm[6] == 0);
    CHECK(u16_to_u8(han, 3, sm, 3) == 0 && sm[0] == 0);
    CHECK(u16_to_u8(han, 3, sm, 0) == 0);
    /* every BMP character (minus surrogates) round-trips */
    for (uint32_t c = 1; c < 0x10000; c++) {
        if (c >= 0xD800 && c <= 0xDFFF) continue;
        uint16_t in = (uint16_t)c, back[2];
        char b8[8];
        u16_to_u8(&in, 1, b8, sizeof b8);
        if (u8_to_u16(b8, back, 2) != 1 || back[0] != c) { CHECK(0 && "BMP round trip"); break; }
    }
    /* editing around a surrogate pair (the 倉頡 dictionary has U+2xxxx candidates): "a<pair>b" + lone halves */
    const uint16_t ed[] = {'a', 0xD840, 0xDC0B, 'b', 0xDC00, 0xD800};
    CHECK(u16_before(ed, 0) == 0 && u16_before(ed, 1) == 1 && u16_before(ed, 3) == 2 && u16_before(ed, 4) == 1);
    CHECK(u16_before(ed, 5) == 1 && u16_before(ed, 6) == 1);
    CHECK(u16_after(ed, 6, 0) == 1 && u16_after(ed, 6, 1) == 2 && u16_after(ed, 6, 3) == 1 && u16_after(ed, 6, 6) == 0);
    CHECK(u16_after(ed, 6, 5) == 1 && u16_after(ed, 2, 1) == 1);
    CHECK(u16_fit(ed, 6, 9) == 6 && u16_fit(ed, 4, 4) == 4 && u16_fit(ed, 4, 3) == 3 && u16_fit(ed, 4, 2) == 1);
    CHECK(u16_fit(ed, 4, 1) == 1 && u16_fit(ed, 4, 0) == 0);
    CHECK_DONE("test_utf16");
}
